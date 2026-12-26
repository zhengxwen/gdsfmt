// ===========================================================
//     _/_/_/   _/_/_/  _/_/_/_/    _/_/_/_/  _/_/_/   _/_/_/
//      _/    _/       _/             _/    _/    _/   _/   _/
//     _/    _/       _/_/_/_/       _/    _/    _/   _/_/_/
//    _/    _/       _/             _/    _/    _/   _/
// _/_/_/   _/_/_/  _/_/_/_/_/     _/     _/_/_/   _/_/
// ===========================================================
//
// dParallel.cpp: Functions for parallel computing
//
// Copyright (C) 2007-2026    Xiuwen Zheng
//
// This file is part of CoreArray.
//
// CoreArray is free software: you can redistribute it and/or modify it
// under the terms of the GNU Lesser General Public License Version 3 as
// published by the Free Software Foundation.
//
// CoreArray is distributed in the hope that it will be useful, but
// WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Lesser General Public License for more details.
//
// You should have received a copy of the GNU Lesser General Public
// License along with CoreArray.
// If not, see <http://www.gnu.org/licenses/>.


#include "dParallel.h"

#if defined(COREARRAY_POSIX_THREAD)
#   include <sched.h>   // sched_yield
#endif


namespace CoreArray
{
	namespace Parallel
	{
		namespace _INTERNAL
		{
			/// Let another thread use the current core
			static void _pYieldThread()
			{
			#if defined(COREARRAY_POSIX_THREAD)
				sched_yield();
			#elif defined(COREARRAY_PLATFORM_WINDOWS)
				SwitchToThread();
			#endif
			}

			/// Hold the worker threads until the main thread has created all of them
			/** A thread starts running as soon as it is created, while the main thread
			 *  is still creating the next ones. If one can not be created, the threads
			 *  already running leave without calling the user-defined function, where
			 *  they may wait for the main thread or for each other forever. **/
			class COREARRAY_DLL_LOCAL _pStartGate
			{
			public:
				_pStartGate(): fState(gsWait) { }
				/// called by a worker thread, return false if it should leave
				bool Wait()
				{
					// it is a short wait, so check repeatedly before sleeping, since
					// the system may wake up a sleeping thread on a slower core
					for (int i=0; i < NUM_CHECK; i++)
					{
						{
							TdAutoMutex Lock(&fMutex);
							if (fState != gsWait) return (fState == gsStart);
						}
						_pYieldThread();
					}
					TdAutoMutex Lock(&fMutex);
					while (fState == gsWait) fCond.Wait(fMutex);
					return (fState == gsStart);
				}
				/// called by the main thread, only the first call has an effect
				void Open(bool Start)
				{
					TdAutoMutex Lock(&fMutex);
					if (fState == gsWait)
					{
						fState = Start ? gsStart : gsLeave;
						fCond.Broadcast();
					}
				}
			private:
				/// the number of checks before sleeping, it takes 1 millisecond or more
				static const int NUM_CHECK = 5000;
				enum { gsWait, gsStart, gsLeave } fState;
				CdThreadMutex fMutex;
				CdThreadCondition fCond;
			};

			struct COREARRAY_DLL_DEFAULT _pThreadStruct
			{
				void (*proc)(CoreArray::CdThread *, int, void*);
				int ThreadIndex;
				void *Param;
				CoreArray::Parallel::CParallelBase *cpBase;
				_pStartGate *Gate;
			};

			int _pDoThread(CoreArray::CdThread *Thread, _pThreadStruct Data)
			{
				if (!Data.Gate->Wait()) return 0;
				Data.cpBase->InitThread();

				COREARRAY_PARALLEL_TRY
					// direct call avoids UB function-pointer cast
					(*Data.proc)(Thread, Data.ThreadIndex, Data.Param);
				COREARRAY_PARALLEL_CATCH

				Data.cpBase->DoneThread();
				return 0;
			}
		}
	}
}

using namespace std;
using namespace CoreArray;
using namespace CoreArray::Parallel;


// CdBaseProgression

static const char *errPercentMode = "Invalid TPercentMode value!";
static const int TotalProg[4] = { 100, 10, 4, 2 };
static const int IncProg[4] = { 1, 10, 25, 50 };

CdBaseProgression::CdBaseProgression(TPercentMode permode)
{
	if ((permode < tp01) || (permode > tp50))
		throw ErrCoreArray(errPercentMode);
	fMode = permode;
	Init(0);
}

void CdBaseProgression::Init(C_Int64 TotalCnt)
{
	if (TotalCnt < 0) TotalCnt = 0;
	fTotal = TotalCnt;

	// use double consistently; long double has platform-dependent precision
	// (64-bit on MSVC, 80-bit on x86 gcc/clang, 128-bit on some ARM64/PPC)
	const double step = double(TotalCnt) / double(TotalProg[fMode]);
	double start = 0.1;  // small offset to avoid rounding the first threshold to 0
	int i;
	for (i=0; i < TotalProg[fMode]; i++)
	{
		start += step;
		vProg[i] = (C_Int64)(start);
	}
	vProg[i] = TdTraits<C_Int64>::Max();
    vCurrent = 0;
	vptrProg = &vProg[0];
	fPercent = 0;
}

bool CdBaseProgression::Forward(C_Int64 step)
{
	vCurrent += step;
	if (vCurrent >= *vptrProg)
	{
		while (vCurrent >= *vptrProg)
        {
			vptrProg++;
			fPercent += IncProg[fMode];
		}
        ShowProgress();
		return true;
	}
	return false;
}

void CdBaseProgression::ShowProgress()
{
	// do nothing ...
}

void CdBaseProgression::SetMode(TPercentMode mode)
{
	if ((mode < tp01) || (mode > tp50))
		throw ErrCoreArray(errPercentMode);
	fMode = mode;
	Init(fTotal);
}


// CdConsoleProgress

CdConsoleProgress::CdConsoleProgress(TPercentMode permode):
	CdBaseProgression(permode)
{ }

void CdConsoleProgress::ShowProgress()
{
	#ifndef COREARRAY_NO_STD_IN_OUT

	if (Info.empty())
	{
		cout << NowDateToStr() << "\t" << fPercent << "%" << endl;
	} else {
		cout << Info << "\t" << NowDateToStr() << "\t" << fPercent << "%" << endl;
    }

	#endif
}


// CParallelBase

static const char *ERR_NUM_THREAD = "Invalid number of threads (%d)";

CParallelBase::CParallelBase(int _nThread)
{
	if (_nThread < 1)
		throw ErrParallel(ERR_NUM_THREAD, _nThread);
	fnThread = _nThread;
	fProgress = NULL;
}

CParallelBase::~CParallelBase()
{
	CloseThreads();
	if (fProgress)
	{
		delete fProgress;
		fProgress = NULL;
	}
}

void CParallelBase::InitThread()
{
	// do nothing ...
	// DisableFPUException();
}

void CParallelBase::DoneThread()
{
	// do nothing ...
}

void CParallelBase::CloseThreads()
{
	vector<CdThread*>::iterator it;
	for (it=fThreads.begin(); it!=fThreads.end(); it++)
	{
		// not in the list any more before it is deleted
		CdThread *p = *it;
		*it = NULL;
		delete p;
	}
	fThreads.clear();
}

void CParallelBase::SetNumThread(int _nThread)
{
	CloseThreads();
	if (_nThread < 1)
    	throw ErrParallel(ERR_NUM_THREAD, _nThread);
	fnThread = _nThread;
}

void CParallelBase::AutoSetnThread()
{
	fnThread = Mach::GetCPU_NumOfCores();
	if (fnThread < 1) fnThread = 1;
}


void CParallelBase::RunThreads(CParallelBase::TProc Proc, void *param)
{
	if (!Proc) return;
	CloseThreads();

	_INTERNAL::_pStartGate Gate;
	try {
		if (fnThread > 1)
		{
			fThreads.resize(fnThread-1);
			for (int i=0; i < fnThread-1; i++)
			{
				_INTERNAL::_pThreadStruct pd;
				pd.proc = Proc;
				pd.ThreadIndex = i+1;
				pd.cpBase = this;
				pd.Param = param;
				pd.Gate = &Gate;
				fThreads[i] = new CdThread;
				fThreads[i]->BeginThread(_INTERNAL::_pDoThread, pd);
			}
			Gate.Open(true);
		}

		InitThread();

		COREARRAY_PARALLEL_TRY
			// direct call avoids UB function-pointer cast
			(*Proc)(NULL, 0, param);
		COREARRAY_PARALLEL_CATCH

		DoneThread();
	} catch (...) {
		Gate.Open(false);
		// wait for the worker threads, since they are still using 'param'
		CloseThreads();
		throw;
	}

	JoinThreads();
}

void CParallelBase::JoinThreads()
{
	// join all worker threads, and keep the first error
	bool has_error = false;
	string msg;
	for (size_t i=0; i < fThreads.size(); i++)
	{
		string s;
		bool err = false;
		try {
			// the exit code is not 0 only if there is an exception
			err = (fThreads[i]->EndThread() != 0);
			if (err) s = fThreads[i]->ErrorInfo();
		} catch (std::exception &E) {
			err = true; s = E.what();
		}
		if (err && !has_error) { has_error = true; msg = s; }
	}
	CloseThreads();
	if (has_error)
		throw ErrParallel(msg.empty() ? string("Unknown error in a thread.") : msg);
}

void CParallelBase::SetProgress(CdBaseProgression *Val)
{
	TdAutoMutex AutoMutex(&fMutex);
	if (fProgress) delete fProgress;
	fProgress = Val;
}

void CParallelBase::SetConsoleProgress(CdBaseProgression::TPercentMode mode)
{
	TdAutoMutex AutoMutex(&fMutex);
	if (dynamic_cast<CdConsoleProgress*>(fProgress))
    	return;
	if (fProgress) delete fProgress;
    fProgress = new CdConsoleProgress(mode);
}


// CParallelSection

CParallelSection::CParallelSection(int _nThread): CParallelBase(_nThread)
{
	_ptr = NULL;
}

CParallelSection::~CParallelSection()
{ }


// CParallelQueue

CParallelQueue::CParallelQueue(int _nThread):
	CParallelBase(_nThread), CdThreadsSuspending()
{
	_ptr = NULL;
}

CParallelQueue::~CParallelQueue()
{ }


// CParallelQueueEx

CParallelQueueEx::CParallelQueueEx(int _nThread):
	CParallelQueue(_nThread)
{ }

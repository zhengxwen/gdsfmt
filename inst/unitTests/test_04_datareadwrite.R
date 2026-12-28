#############################################################
#
# DESCRIPTION: test data dimension
#

source(system.file("unitTests", "include.r", package="gdsfmt"))



#############################################################
#
# test functions
#

test.data.read_write <- function()
{
	on.exit({
		showfile.gds(closeall=TRUE, verbose=FALSE)
		unlink("tmp.gds", force=TRUE)
	})

	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n\n>>>> test.data.read_write <<<<\n")

	valid.dta <- get(load(sprintf("%s/valid/standard.RData", base.path)))

	for (n in type.list)
	{
		if (verbose) cat(n, "\t", sep="")
		if (n %in% c("vl_uint", "vl_int")) next

		dta <- matrix(valid.dta[[sprintf("valid1.%s", n)]], nrow=50, ncol=40)

		set.seed(1000)
		rows <- as.integer(runif(500) * 50) + 1
		cols <- as.integer(runif(500) * 40) + 1

		r.dta <- matrix(0, nrow=nrow(dta), ncol=ncol(dta))
		w.dta <- dta
		for (i in 1:200)
		{
			i.row <- rows[i]; i.col <- cols[i]
			r.dta[i.row, i.col] <- dta[i.row, i.col]
			w.dta[i.row, i.col] <- 0
		}

		# create a new gds file
		gfile <- createfn.gds("tmp.gds", allow.duplicate=TRUE)

		# append data
		node <- add.gdsn(gfile, "data", val=dta, storage=n)
		
		r2.dta <- matrix(0, nrow=nrow(dta), ncol=ncol(dta))
		for (i in 1:200)
		{
			i.row <- rows[i]; i.col <- cols[i]
			r2.dta[i.row, i.col] <- read.gdsn(node, start=c(i.row, i.col),
				count=c(1, 1))
		}
		for (i in 1:200)
		{
			i.row <- rows[i]; i.col <- cols[i]
			write.gdsn(node, 0, start=c(i.row, i.col), count=c(1, 1))
		}

		closefn.gds(gfile)

		gfile <- openfn.gds("tmp.gds", allow.duplicate=TRUE)
		node <- index.gdsn(gfile, "data")

		checkEquals(r2.dta, r.dta, sprintf("data random read: %s", n))
		checkEquals(read.gdsn(node), w.dta, sprintf("data random write: %s", n))

	 	# close the gds file
		closefn.gds(gfile)
	}
}


test.data.read_write.compress.zip <- function()
{
	on.exit({
		showfile.gds(closeall=TRUE, verbose=FALSE)
		unlink("tmp.gds", force=TRUE)
	})

	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n\n>>>> test.data.read_write.compress.zip <<<<\n")

	valid.dta <- get(load(sprintf("%s/valid/standard.RData", base.path)))
	set.seed(1000)

	for (cp in compress.list)
	{
		if (verbose)
			cat("Compression:", cp, "\n", sep="")

		for (n in type.list)
		{
			if (verbose) cat(n, "\t", sep="")
			if (n %in% c("vl_uint", "vl_int")) next

			dta <- matrix(valid.dta[[sprintf("valid1.%s", n)]], nrow=50, ncol=40)

			rows <- as.integer(runif(500) * 50) + 1
			cols <- as.integer(runif(500) * 40) + 1

			r.dta <- matrix(0, nrow=nrow(dta), ncol=ncol(dta))
			w.dta <- dta
			for (i in 1:200)
			{
				i.row <- rows[i]; i.col <- cols[i]
				r.dta[i.row, i.col] <- dta[i.row, i.col]
				w.dta[i.row, i.col] <- 0
			}

			# create a new gds file
			gfile <- createfn.gds("tmp.gds", allow.duplicate=TRUE)

			# append data
			node <- add.gdsn(gfile, "data", val=dta, storage=n,
				compress=cp, closezip=TRUE)
		
			closefn.gds(gfile)

			gfile <- openfn.gds("tmp.gds", allow.duplicate=TRUE)
			node <- index.gdsn(gfile, "data")

			r2.dta <- matrix(0, nrow=nrow(dta), ncol=ncol(dta))
			for (i in 1:200)
			{
				i.row <- rows[i]; i.col <- cols[i]
				r2.dta[i.row, i.col] <- read.gdsn(node,
					start=c(i.row, i.col), count=c(1, 1))
			}

			checkEquals(r2.dta, r.dta,
				sprintf("data random read (%s): %s", cp, n))

			# close the gds file
			closefn.gds(gfile)
		}

		if (verbose) cat("\n")
	}
}


test.data.read_write.file <- function()
{
	on.exit({
		showfile.gds(closeall=TRUE, verbose=FALSE)
		unlink(c("tmp.gds", "tmp.RData"), force=TRUE)
	})

	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n\n>>>> test.data.read_write.file <<<<\n")

	# the name of file
	fn <- sprintf("%s/valid/standard.RData", base.path)

	for (cp in compress.list)
	{
		if (verbose) cat(cp, "\t", sep="")

		# create a new gds file
		gfile <- createfn.gds("tmp.gds", allow.duplicate=TRUE)

		node <- addfile.gdsn(gfile, "tmp.RData", filename=fn, compress=cp)
		getfile.gdsn(node, "tmp.RData")

		checkEquals(get(load("tmp.RData")), get(load(fn)),
			sprintf("data stream (%s)", cp))

		# close the gds file
		closefn.gds(gfile)
	}
}


test.data.read_selection <- function()
{
	on.exit({
		showfile.gds(closeall=TRUE, verbose=FALSE)
		unlink("tmp.gds", force=TRUE)
	})

	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n\n>>>> test.data.read_selection <<<<\n")

	valid.dta <- get(load(sprintf("%s/valid/standard.RData", base.path)))
	set.seed(1000)

	for (n in type.list)
	{
		if (verbose) cat(n, "\t", sep="")

		dta <- matrix(valid.dta[[sprintf("valid1.%s", n)]], nrow=50, ncol=40)

		# create a new gds file
		gfile <- createfn.gds("tmp.gds", allow.duplicate=TRUE)

		# append data
		node <- add.gdsn(gfile, "data", val=dta, storage=n)

		# for-loop
		for (i in 1:25)
		{
			rsel <- rep(FALSE, nrow(dta))
			rsel[sample.int(length(rsel), 25)] <- TRUE
			csel <- rep(FALSE, ncol(dta))
			csel[sample.int(length(csel), 15)] <- TRUE

			r1.dat <- dta[rsel, csel]
			r2.dat <- readex.gdsn(node, sel=list(rsel, csel))
			checkEquals(r1.dat, r2.dat,
				sprintf("data read with random selection: %s", n))

			# scan by row
			for (j in which(rsel))
			{
				rrsel <- rep(FALSE, length(rsel))
				rrsel[j] <- TRUE
				r1.dat <- dta[rrsel, csel]
				r2.dat <- readex.gdsn(node, sel=list(rrsel, csel))
				checkEquals(r1.dat, r2.dat,
					sprintf("data read with random selection: %s", n))
			}

			# scan by column
			for (j in which(csel))
			{
				ccsel <- rep(FALSE, length(csel))
				ccsel[j] <- TRUE
				r1.dat <- dta[rsel, ccsel]
				r2.dat <- readex.gdsn(node, sel=list(rsel, ccsel))
				checkEquals(r1.dat, r2.dat,
					sprintf("data read with random selection: %s", n))
			}
		}

	 	# close the gds file
		closefn.gds(gfile)
	}
}


# the last column is incomplete when the file is closed, and then more data are
# appended after reopening the file
test.append.incomplete_column <- function()
{
	on.exit({
		showfile.gds(closeall=TRUE, verbose=FALSE)
		unlink(c("tmp.gds", "tmp2.gds"), force=TRUE)
	})

	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n\n>>>> test.append.incomplete_column <<<<\n")

	set.seed(1000)
	NR <- 1000L
	get <- function(node, ...)
	{
		v <- if (is.sparse.gdsn(node)) read.gdsn(node, ..., .sparse=FALSE) else
			read.gdsn(node, ...)
		if (is.character(v)) as.vector(v) else as.integer(v)
	}
	check <- function(node, val, msg)
	{
		checkEquals(objdesp.gdsn(node)$dim, c(NR, length(val) %/% NR), msg)
		checkIdentical(get(node), val, msg)
		# random access
		for (j in unique(c(length(val) %/% NR, 1L, 150L, 101L, 250L)))
		{
			if (j <= length(val) %/% NR)
			{
				checkIdentical(get(node, start=c(1L, j), count=c(-1L, 1L)),
					val[seq.int((j-1L)*NR + 1L, j*NR)], paste(msg, "column", j))
			}
		}
	}

	for (st in c("int32", "bit8", "vl_int", "vl_uint", "string", "cstring",
		"string16", "sp.int32", "sp.real64", "dSparseInt32", "rle.int32",
		"rle.float64", "rle.string"))
	{
		cvt <- if (grepl("string", st)) as.character else as.integer
		# 101.5 columns: the values and zeros go on in the incomplete column
		x <- sample(c(0L, 0L, 1:200), 101L*NR + NR/2L, replace=TRUE)
		i <- 101L*NR
		x[seq.int(i-20L, i+20L)] <- if (st %in% c("sp.int32", "rle.int32")) 0L else 7L
		x <- cvt(x); xx <- x[seq_len(i)]
		y <- cvt(sample(c(0L, 1:200), 200L*NR, replace=TRUE))

		f <- createfn.gds("tmp.gds")
		for (nm in c("a", "b", "c"))
		{
			n <- add.gdsn(f, nm, storage=st, valdim=c(NR, 0L))
			suppressWarnings(append.gdsn(n, x))
		}
		n <- add.gdsn(f, "zero", storage=st, valdim=c(NR, 0L))
		suppressWarnings(append.gdsn(n, x[1:900]))
		n <- add.gdsn(f, "y", y, storage=st, valdim=c(NR, 200L))
		closefn.gds(f)

		# copy the node to another file, and append more to the new node
		f <- openfn.gds("tmp.gds")
		f2 <- createfn.gds("tmp2.gds")
		check(index.gdsn(f, "a"), xx, paste(st, "reopened"))
		copyto.gdsn(f2, index.gdsn(f, "a"))
		n <- index.gdsn(f2, "a")
		append.gdsn(n, y)
		check(n, c(xx, y), paste(st, "copied"))
		closefn.gds(f2); closefn.gds(f)

		f <- openfn.gds("tmp.gds", readonly=FALSE)
		append.gdsn(index.gdsn(f, "a"), y)
		append.gdsn(index.gdsn(f, "b"), index.gdsn(f, "y"))
		append.gdsn(index.gdsn(f, "zero"), y)
		if (st != "cstring")
		{
			setdim.gdsn(index.gdsn(f, "c"), c(NR, 150L))
			append.gdsn(index.gdsn(f, "c"), y)
		}
		z <- c(xx, rep(cvt(if (grepl("string", st)) "" else 0L), 49L*NR), y)
		for (k in 1:2)
		{
			check(index.gdsn(f, "a"), c(xx, y), paste(st, "append", k))
			check(index.gdsn(f, "b"), c(xx, y), paste(st, "append a node", k))
			check(index.gdsn(f, "zero"), y, paste(st, "no complete column", k))
			if (st != "cstring")
				check(index.gdsn(f, "c"), z, paste(st, "longer", k))
			closefn.gds(f)
			f <- openfn.gds("tmp.gds")
		}
		closefn.gds(f)
	}
}


# the dimension is changed when the last column is incomplete
test.append.incomplete_column_setdim <- function()
{
	on.exit({
		showfile.gds(closeall=TRUE, verbose=FALSE)
		unlink("tmp.gds", force=TRUE)
	})

	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n\n>>>> test.append.incomplete_column_setdim <<<<\n")

	for (st in c("int32", "vl_int", "string", "sp.int32", "dSparseInt32",
		"rle.int32", "rle.string"))
	{
		cvt <- if (grepl("string", st)) as.character else as.integer
		get <- function(n) as.vector(if (is.sparse.gdsn(n))
			read.gdsn(n, .sparse=FALSE) else read.gdsn(n))
		for (val in list(101:114, rep(7L, 14L)))
		{
			for (cp in c("", "ZIP_RA"))
			{
				f <- createfn.gds("tmp.gds")
				n <- add.gdsn(f, "x", storage=st, valdim=c(5L, 0L), compress=cp)
				suppressWarnings(append.gdsn(n, cvt(val)))
				closefn.gds(f)
				# the same number of elements
				for (dm in list(10L, c(2L, 5L), 10L))
				{
					f <- openfn.gds("tmp.gds", readonly=FALSE)
					n <- index.gdsn(f, "x")
					setdim.gdsn(n, dm)
					checkIdentical(get(n), cvt(val[1:10]), paste(st, cp, "setdim"))
					closefn.gds(f)
				}
				f <- openfn.gds("tmp.gds", readonly=FALSE)
				n <- index.gdsn(f, "x")
				# a copy of the node
				k <- add.gdsn(f, "copy", storage=st)
				append.gdsn(k, n)
				append.gdsn(k, cvt(1:3))
				checkIdentical(get(k), cvt(c(val[1:10], 1:3)), paste(st, cp, "copy"))
				if (cp != "") compression.gdsn(n, "")
				append.gdsn(n, cvt(1:3))
				for (i in 1:2)
				{
					checkIdentical(get(n), cvt(c(val[1:10], 1:3)), paste(st, cp, i))
					closefn.gds(f)
					f <- openfn.gds("tmp.gds")
					n <- index.gdsn(f, "x")
				}
				closefn.gds(f)
			}
		}

		# no row
		f <- createfn.gds("tmp.gds")
		n <- add.gdsn(f, "x", matrix(cvt(integer()), nrow=0L, ncol=3L), storage=st)
		dm <- objdesp.gdsn(n)$dim
		checkEquals(dm[1L], 0L, paste(st, "no row"))
		checkException(append.gdsn(n, cvt(1:3)), silent=TRUE)
		checkEquals(objdesp.gdsn(n)$dim, dm, paste(st, "no row"))
		closefn.gds(f)
	}
}

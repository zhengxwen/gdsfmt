#############################################################
#
# DESCRIPTION: test sparse array storage (1-D and 2-D)
#

source(system.file("unitTests", "include.r", package="gdsfmt"))



#############################################################
#
# test functions
#

# a checkpoint for random access is kept at least every 65536 records, also if
# they are appended little by little and the file is reopened each time
test.sparse.index <- function()
{
	on.exit({
		showfile.gds(closeall=TRUE, verbose=FALSE)
		unlink("tmp.gds", force=TRUE)
	})

	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n\n>>>> test.sparse.index <<<<\n")

	x <- rep(1:10, length.out=20000L)    # 20000 records
	for (s in c("sp.int32", "dSparseInt32", "dSparseReal64"))
	{
		f <- createfn.gds("tmp.gds")
		add.gdsn(f, "x", storage=s)
		for (k in 1:14)
		{
			closefn.gds(f)
			f <- openfn.gds("tmp.gds", readonly=FALSE)
			n <- index.gdsn(f, "x")
			append.gdsn(n, x)
		}
		sync.gds(f)
		# a checkpoint takes 14 bytes
		checkTrue(diagnosis.gds(n)$index$total_size >= 14*(280000 %/% 65536),
			paste(s, "the number of checkpoints"))
		checkEquals(read.gdsn(n, .sparse=FALSE), rep(x, 14L), paste(s, "all"))
		for (i in c(270001L, 65530L, 131070L, 5L))
		{
			checkEquals(read.gdsn(n, start=i, count=9L, .sparse=FALSE),
				rep(x, 14L)[i+0:8], paste(s, "random access", i))
		}
		closefn.gds(f)
	}
}


test.sparse.array <- function()
{
	on.exit({
		showfile.gds(closeall=TRUE, verbose=FALSE)
		unlink("tmp.gds", force=TRUE)
	})

	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n\n>>>> test.sparse.array <<<<\n")

	f <- createfn.gds("tmp.gds")
	on.exit(closefn.gds(f), add=TRUE, after=FALSE)

	# ---- 1-D sparse integer (regression: used to return only the 1st nonzero) ----
	v1 <- integer(500L); v1[c(10L, 200L, 450L)] <- c(11L, 22L, 33L)
	add.gdsn(f, "sp1", v1, storage="sp.int32")
	# ---- larger 1-D sparse ----
	v2 <- integer(100000L); p2 <- seq(1L, 100000L, 100L); v2[p2] <- as.integer(p2)
	add.gdsn(f, "sp2", v2, storage="sp.int32")
	# ---- 1-D sparse double ----
	v3 <- numeric(20L); v3[c(3L, 7L, 15L)] <- c(1.5, 2.25, -4.0)
	add.gdsn(f, "sp3", v3, storage="sp.real64")
	# ---- 2-D sparse integer ----
	m <- matrix(0L, 4L, 5L); m[2,1] <- 7L; m[1,3] <- 3L; m[4,2] <- 9L; m[3,5] <- 2L
	add.gdsn(f, "spm", m, storage="sp.int32")
	sync.gds(f)

	r1 <- as.integer(as.matrix(read.gdsn(index.gdsn(f, "sp1"))))
	r2 <- as.integer(as.matrix(read.gdsn(index.gdsn(f, "sp2"))))
	r3 <- as.numeric(as.matrix(read.gdsn(index.gdsn(f, "sp3"))))
	rm <- as.matrix(read.gdsn(index.gdsn(f, "spm")))

	checkEquals(r1, v1, "1-D sparse int (3 nonzeros)")
	checkEquals(r2, v2, "1-D sparse int (1000 nonzeros)")
	checkEquals(r3, v3, "1-D sparse double")
	checkEquals(unname(rm), m, "2-D sparse int")
	# explicit nnz check for the regression
	checkEquals(sum(r1 != 0L), 3L, "1-D sparse must keep all nonzeros")
}

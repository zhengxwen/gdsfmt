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


test.sparse.functions <- function()
{
	on.exit({
		showfile.gds(closeall=TRUE, verbose=FALSE)
		unlink("tmp.gds", force=TRUE)
	})

	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n\n>>>> test.sparse.functions <<<<\n")

	m <- matrix(c(0L, 3L, 0L, 0L, 5L, 6L), nrow=2L)
	for (s in c("sp.int32", "dSparseInt32"))
	{
		f <- createfn.gds("tmp.gds")
		n <- add.gdsn(f, "m", m, storage=s)

		# replace the zeros
		v <- m; v[v == 0L] <- 9L
		checkEquals(read.gdsn(n, .value=0L, .substitute=9L), v, paste(s, ".value=0"))
		checkEquals(readex.gdsn(n, list(1:2, 2:3), .value=0L, .substitute=9L),
			v[, 2:3], paste(s, ".value=0 with a selection"))

		# a selection of numbers in assign.gdsn
		k <- add.gdsn(f, "k", storage=n)
		assign.gdsn(k, n, seldim=list(2:1, c(3L, 1L)))
		checkEquals(read.gdsn(k, .sparse=FALSE), m[2:1, c(3L, 1L)],
			paste(s, "assign.gdsn"))

		# '.sparse' for the nodes in a list
		d <- add.gdsn(f, "list", list(x=1:3))
		add.gdsn(d, "y", c(0L, 2L, 0L), storage=s)
		checkEquals(read.gdsn(d, .sparse=FALSE), list(x=1:3, y=c(0L, 2L, 0L)),
			paste(s, "in a list"))

		# nothing can be appended to compressed data, zeros neither
		n <- add.gdsn(f, "z", c(1L, 0L, 2L), storage=s, compress="ZIP_RA",
			closezip=TRUE)
		for (i in 1:2)
		{
			checkException(append.gdsn(n, c(0L, 0L)), silent=TRUE)
			checkException(append.gdsn(n, c(0L, 5L)), silent=TRUE)
			checkEquals(read.gdsn(n, .sparse=FALSE), c(1L, 0L, 2L),
				paste(s, "compressed node", i))
			closefn.gds(f)
			f <- openfn.gds("tmp.gds", readonly=FALSE)
			n <- index.gdsn(f, "z")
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


test.sparse.packedreal <- function()
{
	on.exit({
		showfile.gds(closeall=TRUE, verbose=FALSE)
		unlink("tmp.gds", force=TRUE)
	})

	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n\n>>>> test.sparse.packedreal <<<<\n")

	f <- createfn.gds("tmp.gds")
	on.exit(closefn.gds(f), add=TRUE, after=FALSE)

	# ---- values on the default scale, with NaN, negatives and a value that
	#      rounds to zero ----
	v <- numeric(300L)
	v[c(5L, 20L, 21L, 100L, 250L, 299L)] <- c(0.5, -1.27, NaN, 1.27, 0.001, -0.02)
	ex <- v; ex[250L] <- 0    # 0.001 rounds to the integer 0 on scale 0.01
	n1 <- add.gdsn(f, "sp8", v, storage="sp.real8")
	# unsigned: negatives cannot be represented, they read back as NaN
	vu <- abs(v); vu[299L] <- 2.55    # 255 is the missing value of 8 bits
	exu <- vu; exu[250L] <- 0; exu[299L] <- NaN
	n2 <- add.gdsn(f, "sp8u", vu, storage="sp.real8u")
	# 16 bits, default scale 0.0001
	v16 <- numeric(300L)
	v16[c(3L, 150L, 151L, 300L)] <- c(3.2767, -3.2767, NaN, 0.00004)
	ex16 <- v16; ex16[300L] <- 0
	n3 <- add.gdsn(f, "sp16", v16, storage="sp.real16")
	n4 <- add.gdsn(f, "sp16u", abs(v16), storage="sp.real16u")
	ex16u <- abs(ex16)

	# ---- a user-defined scale, checked through objdesp; the values are
	#      multiples of the scale so that they come back exactly ----
	m <- matrix(0, 6L, 5L)
	m[2L,1L] <- 32/127; m[1L,3L] <- -95/127; m[4L,2L] <- 1; m[3L,5L] <- NaN
	m[6L,5L] <- -1
	n5 <- add.gdsn(f, "spm", m, storage="sp.real8", scale=1/127)
	p5 <- objdesp.gdsn(n5)$param
	checkEquals(p5$offset, 0, "sp.real8 offset is zero")
	checkEquals(p5$scale, 1/127, "sp.real8 keeps the scale it was given")
	checkTrue(is.sparse.gdsn(n5), "sp.real8 is a sparse array")
	checkEquals(objdesp.gdsn(n1)$param$scale, 0.01, "sp.real8 default scale")
	checkEquals(objdesp.gdsn(n3)$param$scale, 0.0001, "sp.real16 default scale")

	# a nonzero offset is refused
	checkException(add.gdsn(f, "bad", storage="sp.real8", offset=1),
		"sp.real8 refuses a nonzero offset")
	# storage=node copies the scale
	n6 <- add.gdsn(f, "spm2", storage=n5)
	checkEquals(objdesp.gdsn(n6)$param$scale, 1/127, "storage=node copies the scale")
	append.gdsn(n6, n5)
	# copyto.gdsn copies the scale, with and without compression
	fd <- addfolder.gdsn(f, "copy")
	copyto.gdsn(fd, n5)
	n10 <- add.gdsn(f, "spz", m, storage="sp.real16", scale=1/127,
		compress="LZ4_RA", closezip=TRUE)
	copyto.gdsn(fd, n10)
	for (nm in c("spm", "spz"))
	{
		n <- index.gdsn(fd, nm)
		checkEquals(objdesp.gdsn(n)$param$scale, 1/127,
			paste("copyto.gdsn copies the scale:", nm))
		checkEquals(read.gdsn(n, .sparse=FALSE), m,
			paste("copyto.gdsn copies the values:", nm))
	}

	# ---- append across scales: the values are re-rounded on the new scale ----
	n7 <- add.gdsn(f, "sp8b", storage="sp.real8", scale=0.02)
	append.gdsn(n7, n1)
	ex7 <- ex; ex7[c(20L, 100L)] <- c(-1.28, 1.28)    # 63.5 rounds to 64
	# ---- append with the same scale, large enough for copying the records ----
	big <- numeric(200000L); pb <- seq(1L, 200000L, 7L)
	big[pb] <- round(sin(pb), 2)
	n8 <- add.gdsn(f, "big", big, storage="sp.real8")
	n9 <- add.gdsn(f, "big2", storage="sp.real8")
	append.gdsn(n9, n8); append.gdsn(n9, n8)
	sync.gds(f)

	# ---- read back, dense and sparse ----
	r1 <- read.gdsn(n1, .sparse=FALSE)
	checkEquals(r1, ex, "sp.real8 round trip")
	checkEquals(as.numeric(as.matrix(read.gdsn(n1, .sparse=TRUE))), ex,
		"sp.real8 as a sparse matrix")
	checkEquals(read.gdsn(n2, .sparse=FALSE), exu, "sp.real8u round trip")
	checkEquals(read.gdsn(n3, .sparse=FALSE), ex16, "sp.real16 round trip")
	checkEquals(read.gdsn(n4, .sparse=FALSE), ex16u, "sp.real16u round trip")
	checkEquals(read.gdsn(n5, .sparse=FALSE), m, "sp.real8 matrix, scale 1/127")
	checkEquals(as.matrix(read.gdsn(n5, .sparse=TRUE)), m, check.attributes=FALSE,
		"sp.real8 matrix as a sparse matrix")
	checkEquals(read.gdsn(n6, .sparse=FALSE), m, "append with the same scale")
	checkEquals(read.gdsn(n7, .sparse=FALSE), ex7, "append across scales")
	checkEquals(read.gdsn(n9, .sparse=FALSE), c(big, big), "large append")
	# random access and selection
	checkEquals(read.gdsn(n1, start=20L, count=2L, .sparse=FALSE), ex[20:21],
		"sp.real8 random access")
	sel <- rep(c(TRUE, FALSE), 150L)
	checkEquals(readex.gdsn(n1, sel, .sparse=FALSE), ex[sel], "sp.real8 selection")
	checkEquals(read.gdsn(n5, start=c(1L,3L), count=c(6L,2L), .sparse=FALSE), m[,3:4],
		"sp.real8 matrix block")

	# ---- reopen: the scale is stored in the file ----
	closefn.gds(f)
	f <- openfn.gds("tmp.gds")
	n5 <- index.gdsn(f, "spm")
	checkEquals(objdesp.gdsn(n5)$param$scale, 1/127, "scale survives reopening")
	checkEquals(read.gdsn(n5, .sparse=FALSE), m, "values survive reopening")
	checkEquals(read.gdsn(index.gdsn(f, "sp16"), .sparse=FALSE), ex16,
		"sp.real16 survives reopening")
	checkEquals(read.gdsn(index.gdsn(f, "big2"), start=100000L, count=10L,
		.sparse=FALSE),
		big[100000:100009], "large append random access after reopening")
}


# the bytes of a node, and the same results as the format before v1.50.4
test.sparse.format <- function()
{
	on.exit({
		showfile.gds(closeall=TRUE, verbose=FALSE)
		unlink("tmp.gds", force=TRUE)
	})

	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n\n>>>> test.sparse.format <<<<\n")

	f <- createfn.gds("tmp.gds")
	size <- function(n) objdesp.gdsn(n)$size

	# ---- the size: numbers of zeros take 1, 2 and 3 bytes ----
	x <- c(rep(0L, 127L), 1L, rep(0L, 128L), 2L, rep(0L, 16383L), 3L,
		rep(0L, 16384L), 4L, 5L)
	n <- add.gdsn(f, "size", x, storage="sp.uint8")
	checkEquals(size(n), (1+2+2+3+1) + 5, "size of the records")
	append.gdsn(n, rep(0L, 10L))    # one more record with the value zero
	sync.gds(f)
	checkEquals(size(n), 14 + 2, "size of the zeros at the end")
	append.gdsn(n, c(0L, 6L))
	checkIdentical(read.gdsn(n, .sparse=FALSE), c(x, rep(0L, 11L), 6L), "values")
	# zeros in the file are not given as non-zero values
	m <- read.gdsn(n)
	checkEquals(m@x, 1:6, "non-zero values only")
	checkEquals(m@i, which(c(x, rep(0L, 11L), 6L) != 0L) - 1L, "row indices")
	# a value rounded to zero is a zero
	n <- add.gdsn(f, "round", c(0.4, 1, 0.3), storage="sp.int32")
	checkEquals(read.gdsn(n)@x, 1, "a value rounded to zero")

	# ---- a checkpoint (14 bytes) every 65536 records, also if they are
	#      appended little by little and the file is reopened each time ----
	x <- rep(c(0L, 1L, 2L), length.out=30000L)    # 20000 records
	add.gdsn(f, "idx", storage="sp.uint8")
	for (k in 1:7)
	{
		closefn.gds(f)
		f <- openfn.gds("tmp.gds", readonly=FALSE)
		n <- index.gdsn(f, "idx")
		append.gdsn(n, x)
	}
	sync.gds(f)
	checkEquals(diagnosis.gds(n)$index$total_size, 2*14, "two checkpoints")
	checkIdentical(read.gdsn(n, start=200000L, count=9L, .sparse=FALSE),
		rep(x, 7L)[200000:200008], "random access with checkpoints")

	# ---- the new and old formats, with checkpoints ----
	set.seed(1000)
	NR <- 997L; NC <- 400L
	x <- integer(NR*NC)
	i <- sample.int(length(x), length(x) %/% 4L)
	x[i] <- sample.int(100L, length(i), replace=TRUE)
	x[(100000:180000)] <- 0L; x[seq.int(length(x)-2000L, length(x))] <- 0L
	x <- matrix(x, nrow=NR)
	k1 <- sort(sample.int(NR, 200L)); k2 <- sort(sample.int(NC, 50L))
	for (s in c("Int8", "Int16", "Int32", "Int64", "UInt8", "UInt16", "UInt32",
		"UInt64", "Real32", "Real64"))
	{
		n1 <- add.gdsn(f, paste0("new", s), storage=paste0("sp.", tolower(s)),
			valdim=c(NR, 0L))
		n2 <- add.gdsn(f, paste0("old", s), storage=paste0("dSparse", s),
			valdim=c(NR, 0L))
		checkIdentical(objdesp.gdsn(n1)$storage, paste0("dSp", s), "new class")
		checkIdentical(objdesp.gdsn(n2)$storage, paste0("dSparse", s), "old class")
		checkTrue(is.sparse.gdsn(n1) && is.sparse.gdsn(n2), "sparse")
		for (n in list(n1, n2))
		{
			append.gdsn(n, x)
			append.gdsn(n, x)
		}
		sync.gds(f)
		checkTrue(size(n1) < size(n2), "the new format is smaller")
		# another node of the same class, of the other class
		n3 <- add.gdsn(f, paste0("copy", s), storage=n2)
		checkIdentical(objdesp.gdsn(n3)$storage, paste0("dSparse", s), "same class")
		append.gdsn(n3, n2)
		n4 <- add.gdsn(f, paste0("conv", s), storage=n1)
		append.gdsn(n4, n2)
		append.gdsn(n4, n1)
		xx <- cbind(x, x)
		for (n in list(n1, n2, n3))
		{
			storage.mode(xx) <- storage.mode(v <- read.gdsn(n, .sparse=FALSE))
			checkIdentical(v, xx, paste(s, "all"))
			checkEquals(as.matrix(read.gdsn(n)), xx, paste(s, "sparse"),
				check.attributes=FALSE)
			for (j in c(350L, 5L, 799L, 401L))
			{
				checkIdentical(read.gdsn(n, start=c(9L, j), count=c(700L, 2L),
					.sparse=FALSE), xx[9:708, j+0:1], paste(s, "block"))
			}
			sel <- list(is.element(seq_len(NR), k1), is.element(seq_len(2L*NC), k2))
			checkIdentical(readex.gdsn(n, sel, .sparse=FALSE), xx[k1, k2],
				paste(s, "selection"))
			checkEquals(as.matrix(readex.gdsn(n, sel)), xx[k1, k2],
				paste(s, "sparse selection"), check.attributes=FALSE)
		}
		checkIdentical(read.gdsn(n4, .sparse=FALSE), cbind(xx, xx), "conversion")
		delete.gdsn(n3); delete.gdsn(n4)
	}

	# ---- reopen, shorten and append ----
	closefn.gds(f)
	f <- openfn.gds("tmp.gds", readonly=FALSE)
	for (nm in c("newInt32", "oldInt32"))
	{
		n <- index.gdsn(f, nm)
		storage.mode(xx) <- "integer"
		for (nc in c(777L, 300L, 180L, 101L))
		{
			setdim.gdsn(n, c(NR, nc))
			append.gdsn(n, x[, 1:3])
			xx <- cbind(xx[, seq_len(nc)], x[, 1:3])
			checkIdentical(read.gdsn(n, .sparse=FALSE), xx, paste(nm, "shortened", nc))
			checkIdentical(read.gdsn(n, start=c(1L, nc), count=c(-1L, 1L),
				.sparse=FALSE), xx[, nc], paste(nm, "random access", nc))
		}
		xx <- cbind(x, x)
	}
}


# nothing is changed if there is an error
test.sparse.errors <- function()
{
	on.exit({
		showfile.gds(closeall=TRUE, verbose=FALSE)
		unlink(c("tmp.gds", "tmp2.gds"), force=TRUE)
	})

	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n\n>>>> test.sparse.errors <<<<\n")

	# an existing node is not removed
	f <- createfn.gds("tmp.gds")
	add.gdsn(f, "x", 1:5)
	checkException(add.gdsn(f, "x", c(0, 1), storage="sp.real8", offset=1,
		replace=TRUE), silent=TRUE)
	checkEquals(read.gdsn(index.gdsn(f, "x")), 1:5, "the old node")

	# append damaged data
	val <- rep(1:200, 1500L)
	f2 <- createfn.gds("tmp2.gds")
	n <- add.gdsn(f2, "x", val, storage="sp.int32")
	ofs <- diagnosis.gds(n)$data$chunk_offset[1L]
	closefn.gds(f2)
	dat <- readBin("tmp2.gds", "raw", file.size("tmp2.gds"))
	for (b in c(0xFF, 0x03))    # invalid numbers of zeros, or wrong ones
	{
		d <- dat
		d[ofs + 100000 + 1:20] <- as.raw(b)
		writeBin(d, "tmp2.gds")
		f2 <- openfn.gds("tmp2.gds")
		src <- index.gdsn(f2, "x")
		for (cp in c("", "ZIP"))
		{
			for (v in list(integer(), 7:8, c(7L, 0L, 8L, 0L, 0L)))
			{
				n <- add.gdsn(f, "y", storage="sp.int32", compress=cp, replace=TRUE)
				append.gdsn(n, v)
				checkException(append.gdsn(n, src), silent=TRUE)
				checkEquals(objdesp.gdsn(n)$dim, length(v), "the length")
				append.gdsn(n, 11:13)
				append.gdsn(n, val)
				v <- c(v, 11:13, val)
				readmode.gdsn(n)
				for (k in 1:2)
				{
					checkEquals(read.gdsn(n, .sparse=FALSE), v, "all values")
					checkEquals(read.gdsn(n, 150001L, 6L, .sparse=FALSE),
						v[150001:150006], "random access")
					closefn.gds(f)
					f <- openfn.gds("tmp.gds", readonly=FALSE)
					n <- index.gdsn(f, "y")
				}
			}
		}
		closefn.gds(f2)
	}
	closefn.gds(f)
}


# read the selected rows and columns of a sparse array
test.sparse.selection <- function()
{
	verbose <- options("test.verbose")$test.verbose
	svt <- requireNamespace("SparseArray", quietly=TRUE)

	on.exit({
		try(closefn.gds(f), silent=TRUE)
		unlink("test.gds", force=TRUE)
	})

	set.seed(1000)
	f <- createfn.gds("test.gds")
	for (st in c("sp.int8", "sp.int32", "sp.real64", "dSparseInt8", "dSparseReal64"))
	{
		if (verbose) cat("\n>>>> test.sparse.selection:", st, "<<<<\n")
		for (nr in c(1L, 63L, 64L, 65L, 300L))
		{
			v <- matrix(rbinom(nr*20L, 1L, 0.2) * sample.int(9L, nr*20L, TRUE), nr)
			v[, 5L] <- 0L; v[, 6L] <- 1L
			n <- add.gdsn(f, "x", v, storage=st, compress="LZ4_RA",
				closezip=TRUE, replace=TRUE)
			a <- array(v, c(nr, 5L, 4L))
			n3 <- add.gdsn(f, "x3", a, storage=st, replace=TRUE)
			n1 <- add.gdsn(f, "x1", c(v), storage=st, replace=TRUE)

			i <- seq_len(nr)
			for (r in list(rep(TRUE, nr), rep(FALSE, nr), i==1L, i==nr, i!=1L,
				i!=nr, i>nr/3 & i<nr/2, i%%2L==0L, i<=64L, i>=64L, i!=64L,
				sample(c(TRUE, FALSE), nr, TRUE), runif(nr)<0.05))
			{
				msg <- paste(st, "nrow:", nr, "selected:", sum(r))
				for (k in list(rep(TRUE, 20L), sample(c(TRUE, FALSE), 20L, TRUE)))
				{
					y <- v[r, k, drop=FALSE]
					x <- readex.gdsn(n, list(r, k), simplify="none")
					checkEquals(dim(x), dim(y), paste(msg, "dimension"))
					checkEquals(as.vector(as.matrix(x)), as.vector(y), msg)
					if (svt)
					{
						x <- readex.gdsn(n, list(r, k), .sparse=2L)
						checkEquals(dim(x), dim(y), paste(msg, "SVT dimension"))
						checkEquals(as.vector(x), as.vector(y), paste(msg, "SVT"))
						checkEquals(SparseArray::nzcount(x), sum(y != 0),
							paste(msg, "SVT number of non-zero values"))
						s <- list(r, k[1:5], c(TRUE, FALSE, TRUE, TRUE))
						x <- readex.gdsn(n3, s, .sparse=2L)
						checkEquals(as.vector(x), as.vector(a[s[[1L]], s[[2L]],
							s[[3L]], drop=FALSE]), paste(msg, "SVT 3 dimensions"))
					}
				}
				# a vector
				k <- rep(r, 20L)
				x <- readex.gdsn(n1, list(k))
				checkEquals(as.vector(as.matrix(x)), v[k], paste(msg, "vector"))
			}
		}
	}
	closefn.gds(f)
}


# read a sparse array as a SVT_SparseArray object
test.sparse.svt <- function()
{
	if (!requireNamespace("SparseArray", quietly=TRUE)) return(invisible())
	verbose <- options("test.verbose")$test.verbose

	on.exit({
		try(closefn.gds(f), silent=TRUE)
		unlink("test.gds", force=TRUE)
	})

	# compare with an ordinary array
	chk <- function(x, y, msg)
	{
		checkTrue(is(x, "SVT_SparseArray"), paste(msg, "class"))
		x <- as.array(x)
		checkIdentical(typeof(x), typeof(y), paste(msg, "type"))
		checkEquals(as.vector(x), as.vector(y), paste(msg, "values"))
		if (length(dim(y)) > 0L)
			checkIdentical(dim(x), dim(y), paste(msg, "dimension"))
	}

	set.seed(1000)
	stype <- c(paste0("sp.", c("int8", "int16", "int32", "int64", "uint8",
		"uint16", "uint32", "uint64", "real32", "real64", "real8", "real16u")),
		"dSparseInt8", "dSparseInt32", "dSparseUInt16", "dSparseReal64")
	for (st in stype)
	{
		if (verbose) cat("\n>>>> test.sparse.svt:", st, "<<<<\n")
		f <- createfn.gds("test.gds")
		for (dm in list(200L, c(40L, 30L), c(9L, 1L, 7L), c(5L, 4L, 3L, 6L)))
		{
			msg <- paste(st, length(dm), "dim")
			v <- sample(c(0, 0, 0, 1, 2, 5), prod(dm), TRUE)
			if (length(dm) > 1L)
			{
				v[seq_len(dm[1L])] <- 0  # no non-zero value in the first column
				dim(v) <- dm
			}
			if (st %in% c("sp.real8", "sp.real16u"))
				n <- add.gdsn(f, "x", v, storage=st, scale=0.5, replace=TRUE)
			else
				n <- add.gdsn(f, "x", v, storage=st, replace=TRUE)

			# read all or a part of it
			chk(read.gdsn(n, .sparse=2L),
				read.gdsn(n, .sparse=FALSE, simplify="none"), msg)
			chk(readex.gdsn(n, .sparse=2L),
				read.gdsn(n, .sparse=FALSE, simplify="none"), msg)
			chk(read.gdsn(n, .sparse=2L, .useraw=TRUE),
				read.gdsn(n, .sparse=FALSE, .useraw=TRUE, simplify="none"),
				paste(msg, "raw"))
			i <- pmin(2L, dm)
			chk(read.gdsn(n, start=i, count=rep(-1L, length(dm)), .sparse=2L),
				read.gdsn(n, start=i, count=rep(-1L, length(dm)),
					.sparse=FALSE, simplify="none"), paste(msg, "start"))

			# selection
			for (sel in list(
				lapply(dm, function(k) sample(c(TRUE, rep_len(c(TRUE, FALSE), k-1L)))),
				lapply(dm, function(k) sample.int(k, 6L, TRUE))))
			{
				chk(readex.gdsn(n, sel, .sparse=2L),
					readex.gdsn(n, sel, .sparse=FALSE, simplify="none"),
					paste(msg, "selection"))
				# replace the values, and zeros should be left out
				x <- readex.gdsn(n, sel, .sparse=2L, .value=1:2,
					.substitute=c(2,0))
				y <- readex.gdsn(n, sel, .sparse=FALSE, simplify="none",
					.value=1:2, .substitute=c(2,0))
				chk(x, y, paste(msg, "replace"))
				checkEquals(SparseArray::nzcount(x), sum(y != 0),
					paste(msg, "number of non-zero values"))
			}
		}
		closefn.gds(f)
	}

	f <- createfn.gds("test.gds")
	# the values are not stored if all of them are one
	n <- add.gdsn(f, "one", matrix(c(0L,1L,1L,0L,2L,1L), 3L), storage="sp.int")
	x <- read.gdsn(n, .sparse=2L)
	checkIdentical(x@SVT, list(list(NULL, 1:2), list(2:1, 1:2)), "tree")
	# the values of the columns are shared after subsetting
	x <- readex.gdsn(n, list(NULL, c(2L,2L)), .sparse=2L, .value=c(1,2),
		.substitute=c(2,3))
	checkEquals(as.matrix(x), matrix(c(0L,3L,2L), 3L, 2L), "duplicated columns")
	# missing values and logical values
	n <- add.gdsn(f, "na", c(0L, NA, 3L, 0L), storage="sp.int32")
	x <- read.gdsn(n, .sparse=2L)
	checkIdentical(as.vector(x), c(0L, NA, 3L, 0L), "missing value")
	x <- read.gdsn(n, .sparse=2L, .value=NA, .substitute=0)
	checkEquals(SparseArray::nzcount(x), 1, "replace missing value")
	n <- add.gdsn(f, "logical", c(0L, 1L, NA, 0L), storage="sp.int32")
	put.attr.gdsn(n, "R.logical")
	x <- read.gdsn(n, .sparse=2L)
	checkIdentical(as.vector(x), c(FALSE, TRUE, NA, FALSE), "logical")
	# no element, or no non-zero value
	n <- add.gdsn(f, "empty", storage="sp.int32", valdim=c(4L, 0L))
	checkIdentical(dim(read.gdsn(n, .sparse=2L)), c(4L, 0L), "no element")
	append.gdsn(n, integer(8L))
	x <- read.gdsn(n, .sparse=2L)
	checkIdentical(dim(x), c(4L, 2L), "zeros")
	checkTrue(is.null(x@SVT), "no non-zero value")
	# 64-bit integers are converted to 32 bits, and may be zero
	n <- add.gdsn(f, "real", c(1, 2^32, 2), storage="float64")
	x <- add.gdsn(f, "int64", storage="sp.int64", valdim=0L)
	append.gdsn(x, n)
	y <- read.gdsn(x, .sparse=FALSE)
	x <- read.gdsn(x, .sparse=2L)
	checkIdentical(as.vector(x), as.vector(y), "64-bit integers")
	checkEquals(SparseArray::nzcount(x), sum(y != 0), "64-bit non-zeros")
	# not a sparse node, and zeros to be replaced
	n <- add.gdsn(f, "dense", 1:6)
	checkIdentical(read.gdsn(n, .sparse=2L), 1:6, "not a sparse node")
	n <- index.gdsn(f, "one")
	checkEquals(read.gdsn(n, .sparse=2L, .value=0, .substitute=9),
		matrix(c(9L,1L,1L,9L,2L,1L), 3L), "replace zeros")
	# invalid values
	for (v in list(3L, -1L, NA))
		checkException(read.gdsn(n, .sparse=v), "invalid .sparse", silent=TRUE)
	closefn.gds(f)
}

#############################################################
#
# DESCRIPTION: test bit matrices with sparse or dense rows ("sp.bit1" storage)
#

source(system.file("unitTests", "include.r", package="gdsfmt"))



#############################################################
#
# helpers
#

# the bytes of the data stream of a node, or NULL on Windows, where a file
# opened by gdsfmt for writing can not be read by others
.bit_raw <- function(node, fn)
{
	if (.Platform$OS.type == "windows") return(NULL)
	d <- diagnosis.gds(node)$data
	con <- file(fn, "rb")
	on.exit(close(con))
	out <- raw(0L)
	for (i in seq_along(d$chunk_offset))
	{
		seek(con, d$chunk_offset[i])
		out <- c(out, readBin(con, "raw", d$chunk_size[i]))
	}
	out[seq_len(d$total_size)]
}

# a matrix with n rows, where the bits at the indices (from 0) are one
.bit_mat <- function(n, ...)
	vapply(list(...), function(i) { v <- integer(n); v[i + 1L] <- 1L; v }, integer(n))

# random bits with different numbers of ones; if mask=TRUE, there are bits which
# are the same in most of the columns
.bit_rand <- function(nrow, ncol, mask=FALSE)
{
	b <- as.integer(runif(nrow) < 0.3)
	m <- vapply(seq_len(ncol), function(j)
	{
		if (mask && (j > ncol/4))
		{
			v <- b; i <- which(runif(nrow) < 0.01); v[i] <- 1L - v[i]
			return(v)
		}
		p <- switch(sample(6L, 1L), 0, 1, 0.01, 0.99, 0.5, 1/nrow)
		as.integer(runif(nrow) < p)
	}, integer(nrow))
	matrix(m, nrow=nrow, ncol=ncol)
}

.bit_read <- function(node, ...)
	read.gdsn(node, simplify="none", .sparse=FALSE, ...)



#############################################################
#
# test functions
#

test.bitmat.format <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.bitmat.format <<<<\n")

	on.exit({ closefn.gds(f); unlink("test.gds", force=TRUE) })
	f <- createfn.gds("test.gds")

	check <- function(val, bytes, msg, node=NULL)
	{
		if (is.null(node))
			node <- add.gdsn(f, "x", val, storage="sp.bit1", replace=TRUE)
		sync.gds(f)
		b <- .bit_raw(node, "test.gds")
		if (!is.null(b))
			checkEquals(as.raw(bytes), b, paste(msg, "bytes"))
		checkEquals(val, .bit_read(node), msg)
	}

	all <- 0:119
	check(.bit_mat(120L, integer()), 0x00, "zeros")
	check(.bit_mat(120L, all), 0x01, "ones")
	check(.bit_mat(120L, c(3,8,9)), c(0x0c,3,4,0), "sparse")
	check(.bit_mat(12L, c(3,8,9)), c(0x0a,0x08,0x03), "dense")
	check(.bit_mat(120L, setdiff(all, 8)), c(0x05,0x08), "flipped")
	check(.bit_mat(2000L, 1999), c(0x08,0xcf,0x0f), "two bytes for an index")
	# all kinds of rows
	check(.bit_mat(120L, c(3,8,9), c(5,11), integer(), setdiff(all, 8), all),
		c(0x0c,3,4,0, 0x08,5,5, 0x00, 0x05,8, 0x01), "rows")
	# a vector has one element in a row
	n <- add.gdsn(f, "v", c(1L, 0L, 1L), storage="sp.bit1")
	sync.gds(f)
	b <- .bit_raw(n, "test.gds")
	if (!is.null(b)) checkEquals(as.raw(c(1,0,1)), b, "vector bytes")
	checkEquals(c(1L, 0L, 1L), read.gdsn(n, .sparse=FALSE), "vector")

	# relative to a mask
	mask <- c(3, 7, 9, seq(20, 119, 2))
	val <- do.call(.bit_mat, c(list(120L), rep(list(mask), 100L),
		list(setdiff(c(0, 1, 6, mask), character()), integer())))
	n <- add.gdsn(f, "x", val, storage="sp.bit1", replace=TRUE)
	checkEquals(1L, bitmask.gdsn(n), "mask")
	# number of bytes * 8 + 4 (the 1st mask), and 0 for no mask
	check(val, c(rep(0x04, 100L), 0x1c,0,0,4, 0x00), "mask", n)
	checkEquals(1L, bitmask.gdsn(n), "the masks have been found")

	invisible()
}


test.bitmat.roundtrip <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.bitmat.roundtrip <<<<\n")

	on.exit({
		try(closefn.gds(f), silent=TRUE)
		unlink("test.gds", force=TRUE)
	})
	set.seed(1000)

	for (nr in c(1L, 7L, 8L, 63L, 64L, 65L, 200L, 1001L))
	{
		for (cp in c("", compress.list))
		{
			msg <- paste0(nr, " rows, '", cp, "'")
			m <- .bit_rand(nr, 100L)
			f <- createfn.gds("test.gds")
			n <- add.gdsn(f, "x", storage="sp.bit1", valdim=c(nr, 0L), compress=cp)
			# different types in memory
			append.gdsn(n, m[, 1:10])
			append.gdsn(n, m[, 11:20] == 1L)
			append.gdsn(n, m[, 21:30] + 0)
			x <- m[, 31:40]; storage.mode(x) <- "raw"
			append.gdsn(n, x)
			append.gdsn(n, m[, 41:100])
			readmode.gdsn(n)
			checkEquals(m, .bit_read(n), msg)
			closefn.gds(f)

			f <- openfn.gds("test.gds")
			n <- index.gdsn(f, "x")
			checkTrue(is.sparse.gdsn(n), "is.sparse")
			checkEquals(m, .bit_read(n), paste(msg, "reopen"))
			i <- sort(sample(nr, 1L)) ; j <- sample(100L, 1L)
			checkEquals(m[i:nr, j:100, drop=FALSE],
				.bit_read(n, start=c(i, j), count=c(-1, -1)), paste(msg, "start"))
			s <- list(runif(nr) < 0.6, runif(100) < 0.3)
			s[[1L]][i] <- s[[2L]][j] <- TRUE
			checkEquals(m[s[[1L]], s[[2L]], drop=FALSE], readex.gdsn(n, s,
				simplify="none", .sparse=FALSE), paste(msg, "selection"))
			checkEquals(colSums(m), apply.gdsn(n, 2L, sum, as.is="double"),
				paste(msg, "apply"))
			if (requireNamespace("Matrix", quietly=TRUE))
			{
				checkEquals(m, unname(as.matrix(read.gdsn(n))),
					paste(msg, "sparse matrix"))
				checkEquals(m[s[[1L]], s[[2L]], drop=FALSE],
					unname(as.matrix(readex.gdsn(n, s, simplify="none"))),
					paste(msg, "sparse matrix with a selection"))
			}
			closefn.gds(f)
		}
	}

	invisible()
}


test.bitmat.append <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.bitmat.append <<<<\n")

	on.exit({
		try(closefn.gds(f), silent=TRUE)
		unlink(c("test.gds", "test2.gds"), force=TRUE)
	})
	set.seed(1000)
	m <- .bit_rand(100L, 60L)

	# reopen the file, with an incomplete column which is never completed
	f <- createfn.gds("test.gds")
	n <- add.gdsn(f, "x", storage="sp.bit1", valdim=c(100L, 0L))
	for (i in 1:20)
	{
		append.gdsn(n, m[1:30, i], check=FALSE)
		checkEquals(c(100L, i - 1L), objdesp.gdsn(n)$dim, "incomplete")
		append.gdsn(n, m[31:100, i])
		checkEquals(m[, 1:i, drop=FALSE], .bit_read(n), "complete")
		append.gdsn(n, rep(1L, i), check=FALSE)
		closefn.gds(f)
		f <- openfn.gds("test.gds", readonly=FALSE)
		n <- index.gdsn(f, "x")
	}

	# resize
	setdim.gdsn(n, c(100L, 7L))
	checkEquals(m[, 1:7], .bit_read(n), "remove columns")
	setdim.gdsn(n, c(100L, 9L))
	checkEquals(cbind(m[, 1:7], 0L, 0L), .bit_read(n), "add columns")
	setdim.gdsn(n, c(100L, 7L))
	append.gdsn(n, m[, 8:60])
	checkEquals(m, .bit_read(n), "append columns")
	# the elements of a column can be reshaped, but their number is fixed
	setdim.gdsn(n, c(2L, 50L, 60L))
	checkEquals(array(m, c(2L, 50L, 60L)), .bit_read(n), "3-dimensional")
	setdim.gdsn(n, c(100L, 60L))
	checkException(setdim.gdsn(n, c(50L, 120L)), silent=TRUE)
	checkException(write.gdsn(n, 1L, start=c(1L, 1L), count=c(1L, 1L)), silent=TRUE)
	checkEquals(m, .bit_read(n), "unchanged")

	# from a node to another, compressed or not
	for (cp in c("", "ZIP_RA:16K", "LZMA_RA:32K"))
	{
		y <- add.gdsn(f, "y", storage="sp.bit1", valdim=c(100L, 0L), compress=cp,
			replace=TRUE)
		append.gdsn(y, m[, 1:2]); append.gdsn(y, n); append.gdsn(y, m[, 3])
		readmode.gdsn(y)
		checkEquals(cbind(m[, 1:2], m, m[, 3]), .bit_read(y), "append a node")
	}
	# from and to "bit1"
	z <- add.gdsn(f, "z", storage="bit1", valdim=c(100L, 0L))
	append.gdsn(z, n)
	checkEquals(m, read.gdsn(z), "to bit1")
	checkEquals(digest.gdsn(z, action="Robject"), digest.gdsn(n, action="Robject"),
		"digest")
	y <- add.gdsn(f, "y", storage="sp.bit1", valdim=c(100L, 0L), replace=TRUE)
	append.gdsn(y, z)
	checkEquals(m, .bit_read(y), "from bit1")
	compression.gdsn(y, "LZMA_RA")
	checkEquals(m, .bit_read(y), "compress")
	compression.gdsn(y, "")
	append.gdsn(y, m[, 1])
	checkEquals(cbind(m, m[, 1]), .bit_read(y), "decompress and append")

	invisible()
}


test.bitmat.mask <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.bitmat.mask <<<<\n")

	on.exit({
		try(closefn.gds(f), silent=TRUE)
		try(closefn.gds(f2), silent=TRUE)
		unlink(c("test.gds", "test2.gds"), force=TRUE)
	})
	set.seed(1000)
	m <- .bit_rand(500L, 1000L, mask=TRUE)

	for (flip in 0:1)
	{
		x <- if (flip) 1L - m else m
		for (cp in c("", "LZMA_RA:32K"))
		{
			msg <- paste0("flip=", flip, " '", cp, "'")
			f <- createfn.gds("test.gds")
			n0 <- add.gdsn(f, "first", 1L)
			n <- add.gdsn(f, "x", x, storage="sp.bit1", compress=cp)
			put.attr.gdsn(n, "note", "text")
			n2 <- add.gdsn(f, "last", 1L)
			readmode.gdsn(n)
			sz <- objdesp.gdsn(n)$size
			dg <- digest.gdsn(n, action="Robject")
			checkEquals(1L, bitmask.gdsn(n), msg)
			# the node is replaced, and 'n' is the new one
			checkEquals(c("first", "x", "last"), ls.gdsn(f), "nodes")
			checkEquals("text", get.attr.gdsn(n)$note, "attribute")
			checkTrue(objdesp.gdsn(n)$size < sz, "size")
			checkEquals(objdesp.gdsn(n)$compress != "", cp != "", "compression")
			checkEquals(x, .bit_read(n), msg)
			checkEquals(dg, digest.gdsn(n, action="Robject"), "digest")
			closefn.gds(f)

			f <- openfn.gds("test.gds", readonly=FALSE)
			n <- index.gdsn(f, "x")
			checkEquals(x, .bit_read(n), paste(msg, "reopen"))
			j <- c(900L, 3L, 500L, 499L)
			for (k in j)
				checkEquals(x[, k], read.gdsn(n, c(1, k), c(-1, 1), .sparse=FALSE), "random access")
			# the masks are copied, and used by the data appended
			f2 <- createfn.gds("test2.gds")
			copyto.gdsn(f2, n)
			y <- index.gdsn(f2, "x")
			checkEquals(objdesp.gdsn(n)$size, objdesp.gdsn(y)$size, "copy, size")
			checkEquals(x, .bit_read(y), "copy")
			if (cp == "")
			{
				s <- objdesp.gdsn(y)$size
				append.gdsn(y, x[, 1000])
				checkTrue(objdesp.gdsn(y)$size - s < 40, "append with a mask")
				checkEquals(cbind(x, x[, 1000]), .bit_read(y), "append")
			}
			closefn.gds(f2)
			closefn.gds(f)
		}
	}

	# no mask is needed
	f <- createfn.gds("test.gds")
	n <- add.gdsn(f, "x", .bit_rand(500L, 300L), storage="sp.bit1")
	checkEquals(0L, bitmask.gdsn(n), "no mask")
	n <- add.gdsn(f, "y", 1:10)
	checkException(bitmask.gdsn(n), silent=TRUE)
	closefn.gds(f)

	invisible()
}


# find a column after many others, with and without the checkpoints
test.bitmat.checkpoint <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.bitmat.checkpoint <<<<\n")

	on.exit({
		try(closefn.gds(f), silent=TRUE)
		unlink("test.gds", force=TRUE)
	})
	set.seed(1000)
	m <- matrix(sample(0:1, 8000L*2000L, replace=TRUE), nrow=8000L)

	f <- createfn.gds("test.gds")
	n <- add.gdsn(f, "x", storage="sp.bit1", valdim=c(8000L, 0L), compress="ZIP_RA:16K")
	for (i in 0:9) append.gdsn(n, m[, i*200L + 1:200])
	readmode.gdsn(n)
	d <- diagnosis.gds(n)
	# one column for each compressed block, except the first one
	b <- cumsum(d$ra_stream$raw)
	b <- b[-length(b)]
	pos <- (1:1999) * 1002  # 1002 bytes for each column
	k <- findInterval(pos - pos %% 16, b)
	checkEquals(sum(diff(c(0L, k)) > 0L)*14, d$index1$total_size, "checkpoints")
	# the compressed blocks are copied as they are
	n2 <- add.gdsn(f, "y", storage="sp.bit1", valdim=c(8000L, 0L), compress="ZIP_RA:16K")
	append.gdsn(n2, n); append.gdsn(n2, n)
	readmode.gdsn(n2)
	closefn.gds(f)

	f <- openfn.gds("test.gds")
	n <- index.gdsn(f, "x"); n2 <- index.gdsn(f, "y")
	checkEquals(c(8000L, 4000L), objdesp.gdsn(n2)$dim, "append a node")
	for (k in c(1999L, 5L, 1000L, 1L, 2000L, 263L, 264L, 262L))
	{
		checkEquals(m[, k], read.gdsn(n, c(1, k), c(-1, 1), .sparse=FALSE), "column")
		for (i in c(0L, 2000L))
		{
			checkEquals(m[, k], read.gdsn(n2, c(1, i+k), c(-1, 1), .sparse=FALSE),
				"column, append")
		}
	}
	closefn.gds(f)

	invisible()
}


# the data saved by sync.gds() are readable even if the writing is not finished
test.bitmat.sync <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.bitmat.sync <<<<\n")
	if (.Platform$OS.type == "windows") return(invisible())

	on.exit({
		try(closefn.gds(f), silent=TRUE)
		try(closefn.gds(f2), silent=TRUE)
		unlink(c("test.gds", "test2.gds"), force=TRUE)
	})
	set.seed(1000)
	m <- .bit_rand(300L, 500L)

	for (cp in c("", "ZIP_RA:16K", "LZMA_RA:32K", "ZIP"))
	{
		f <- createfn.gds("test.gds")
		n <- add.gdsn(f, "x", storage="sp.bit1", valdim=c(300L, 0L), compress=cp)
		append.gdsn(n, m[, 1:200])
		append.gdsn(n, m[1:10, 201], check=FALSE)
		sync.gds(f)
		if (cp != "") append.gdsn(n, c(m[11:300, 201], m[, 202:400]))
		file.copy("test.gds", "test2.gds", overwrite=TRUE)
		f2 <- openfn.gds("test2.gds", readonly=FALSE)
		n2 <- index.gdsn(f2, "x")
		checkEquals(m[, 1:200], .bit_read(n2), paste0("sync '", cp, "'"))
		if (cp == "")
		{
			append.gdsn(n2, m[, 201:500])
			checkEquals(m, .bit_read(n2), "append after sync")
		}
		closefn.gds(f2)
		closefn.gds(f)
	}

	invisible()
}


# there should be an error if the data are damaged
test.bitmat.damaged <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.bitmat.damaged <<<<\n")

	on.exit({
		try(closefn.gds(f), silent=TRUE)
		unlink("test.gds", force=TRUE)
	})

	val <- .bit_mat(120L, c(3,8,9), c(5,11), setdiff(0:119, 8))
	f <- createfn.gds("test.gds")
	add.gdsn(f, "x", val, storage="sp.bit1")
	closefn.gds(f)
	b <- readBin("test.gds", "raw", file.size("test.gds"))
	p <- grepRaw(as.raw(c(0x0c,3,4,0, 0x08,5,5, 0x05,8)), b, fixed=TRUE)

	lst <- list(
		"number of bytes" = c(0, 0xf8),   # more bytes than a dense row
		"index out of range" = c(1, 0x7f),
		"incomplete index" = c(3, 0x80),
		"dense" = c(0, 0x0e),             # a dense row needs 15 bytes
		"reserved" = c(0, 0x0f))
	for (i in seq_along(lst))
	{
		b2 <- b; b2[p + lst[[i]][1L]] <- as.raw(lst[[i]][2L])
		writeBin(b2, "test.gds")
		f <- openfn.gds("test.gds")
		n <- index.gdsn(f, "x")
		checkException(read.gdsn(n, .sparse=FALSE), names(lst)[i], silent=TRUE)
		checkException(read.gdsn(n, .sparse=TRUE), names(lst)[i], silent=TRUE)
		closefn.gds(f)
	}

	invisible()
}

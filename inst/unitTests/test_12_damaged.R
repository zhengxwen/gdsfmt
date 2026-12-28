#############################################################
#
# DESCRIPTION: damaged GDS files
#

library(RUnit)
library(gdsfmt)


#############################################################
#
# test functions
#

.read_file <- function(fn) readBin(fn, "raw", file.size(fn))


# write to a file which was cut off at the end
test.damaged.cut_off_file <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.damaged.cut_off_file <<<<\n")

	on.exit({
		try(closefn.gds(f), silent=TRUE)
		unlink(c("test.gds", "test2.gds"), force=TRUE)
	})
	set.seed(1000)

	# "last" is at the end of the file, so only its data are lost
	val <- 1:3000
	str <- paste0("v", 1:70000)
	f <- createfn.gds("test.gds")
	add.gdsn(f, "int", val, compress="ZIP_RA", closezip=TRUE)
	add.gdsn(f, "str", str)
	add.gdsn(f, "last", runif(5000))
	closefn.gds(f)
	dat <- .read_file("test.gds")

	for (n in c(3, 9, 15, 40, 3000, 30000))
	{
		s <- paste(n, "bytes cut off,")
		writeBin(head(dat, -n), "test2.gds")

		# add a new node and change an old one
		f <- openfn.gds("test2.gds", readonly=FALSE, allow.error=TRUE)
		add.gdsn(f, "new", 1:10)
		put.attr.gdsn(index.gdsn(f, "int"), "attr", strrep("y", 500))
		closefn.gds(f)

		# the file can be opened without 'allow.error=TRUE'
		f <- openfn.gds("test2.gds", readonly=FALSE)
		append.gdsn(index.gdsn(f, "new"), 11:20000)
		closefn.gds(f)

		f <- openfn.gds("test2.gds")
		checkIdentical(c("int", "str", "last", "new"), ls.gdsn(f), paste(s, "nodes"))
		checkIdentical(val, read.gdsn(index.gdsn(f, "int")), paste(s, "integers"))
		checkIdentical(strrep("y", 500), get.attr.gdsn(index.gdsn(f, "int"))$attr,
			paste(s, "attribute"))
		checkIdentical(str, read.gdsn(index.gdsn(f, "str")), paste(s, "strings"))
		checkIdentical(1:20000, read.gdsn(index.gdsn(f, "new")), paste(s, "new node"))
		checkException(read.gdsn(index.gdsn(f, "last")), paste(s, "lost data"),
			silent=TRUE)
		closefn.gds(f)
	}
}


# damaged data in which all elements after the damage have wrong positions
test.damaged.variable_length <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.damaged.variable_length <<<<\n")

	on.exit({
		try(closefn.gds(f), silent=TRUE)
		unlink("test.gds", force=TRUE)
	})

	for (st in c("string", "cstring", "vl_int"))
	{
		if (st == "vl_int")
			val <- rep(c(200L, 5000L), 100000)
		else
			val <- paste0("rs", 100000 + 1:200000)
		f <- createfn.gds("test.gds")
		add.gdsn(f, "x", val, storage=st)
		closefn.gds(f)

		# where the data start in the file
		f <- openfn.gds("test.gds")
		ofs <- diagnosis.gds(index.gdsn(f, "x"))$data$chunk_offset[1L]
		closefn.gds(f)

		# change one byte, which is before the 65537th element
		dat <- .read_file("test.gds")
		i <- ofs + 100000 + 1:40
		if (st == "vl_int")
		{
			# the first byte of an integer becomes the only one
			i <- i[dat[i] >= 0x80][1L]
			dat[i] <- xor(dat[i], as.raw(0x80))
		} else if (st == "cstring")
		{
			# a string becomes two strings
			i <- i[dat[i] != 0][1L]
			dat[i] <- as.raw(0)
		} else {
			# the length before a string "rs..." becomes smaller
			i <- i[dat[i] == charToRaw("r") & dat[i+1] == charToRaw("s")][1L] - 1
			dat[i] <- as.raw(as.integer(dat[i]) - 1L)
		}
		writeBin(dat, "test.gds")

		# an error instead of wrong values, also when reading again
		f <- openfn.gds("test.gds")
		n <- index.gdsn(f, "x")
		for (k in 1:2)
		{
			msg <- tryCatch({ read.gdsn(n); "no error" }, error=conditionMessage)
			checkTrue(grepl("^Damaged (strings|integers) found", msg),
				paste(st, "error message:", msg))
			# the elements after the damaged part
			checkIdentical(val[70000:169999], read.gdsn(n, start=70000, count=100000),
				paste(st, "undamaged elements"))
		}
		closefn.gds(f)
	}
}


# R stops unexpectedly after sync.gds(), when compressed nodes are being written
test.damaged.sync_compressed <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.damaged.sync_compressed <<<<\n")

	# a file being written cannot be copied on Windows
	if (.Platform$OS.type == "windows") return(invisible())

	on.exit({
		try(closefn.gds(f), silent=TRUE)
		try(closefn.gds(f2), silent=TRUE)
		unlink(c("test.gds", "test2.gds"), force=TRUE)
	})
	set.seed(1000)

	newval <- function(st, n)
	{
		switch(st,
			bit2 = sample(0:3, n, replace=TRUE),
			string = as.character(sample.int(1e6, n, replace=TRUE)),
			sp.int32 = sample(c(0L, 0L, 0L, 1:100), n, replace=TRUE),
			rle.int32 = rep(sample.int(100, n, replace=TRUE), length.out=n, each=3),
			sample.int(1e6, n, replace=TRUE))
	}

	st <- c("int32", "bit2", "string", "sp.int32", "rle.int32")
	for (cp in c("ZIP", "ZIP_RA:16K", "LZ4", "LZ4_RA:16K", "LZMA", "LZMA_RA:32K"))
	{
		f <- createfn.gds("test.gds")
		nodes <- lapply(st, function(s) add.gdsn(f, s, storage=s, compress=cp))
		names(nodes) <- st
		val <- lapply(nodes, function(n) NULL)

		append <- function(n)
		{
			for (s in st)
			{
				v <- newval(s, n)
				append.gdsn(nodes[[s]], v)
				val[[s]] <<- c(val[[s]], v)
			}
		}
		# a copy of the file is what is left if R stops at this moment
		check <- function(val, msg)
		{
			file.copy("test.gds", "test2.gds", overwrite=TRUE)
			f2 <<- openfn.gds("test2.gds")
			for (s in st)
			{
				v <- val[[s]]
				# without the values which do not fill a byte
				if (s == "bit2") v <- v[seq_len(length(v) %/% 4L * 4L)]
				checkEquals(v, read.gdsn(index.gdsn(f2, s), .sparse=FALSE),
					paste(cp, s, msg))
			}
			closefn.gds(f2)
		}

		append(5003L)
		sync.gds(f)
		val1 <- val
		check(val1, "after sync.gds()")
		for (i in 1:4)
		{
			append(30001L)
			check(val1, paste("and appending", i))
		}
		sync.gds(f)
		check(val, "after sync.gds() again")
		append(100L)
		closefn.gds(f)

		f <- openfn.gds("test.gds")
		for (s in st)
			checkEquals(val[[s]], read.gdsn(index.gdsn(f, s), .sparse=FALSE),
				paste(cp, s, "closed"))
		closefn.gds(f)
	}
}


# append data to the file left by R stopping unexpectedly after sync.gds()
test.damaged.sync_append <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.damaged.sync_append <<<<\n")

	# a file being written cannot be copied on Windows
	if (.Platform$OS.type == "windows") return(invisible())

	on.exit({
		try(closefn.gds(f), silent=TRUE)
		unlink(c("test.gds", "test2.gds"), force=TRUE)
	})
	set.seed(1000)

	val1 <- list(rep(7L, 1000L), sample(0:9, 100000L, replace=TRUE))
	val2 <- rep(c(7L, 7L, 0L, 3L), 50000L)
	for (st in c("int32", "vl_int", "string", "cstring", "sp.int32",
		"dSparseInt32", "rle.int32", "rle.string"))
	{
		cvt <- if (grepl("string", st)) as.character else as.integer
		get <- function(n) if (is.sparse.gdsn(n)) read.gdsn(n, .sparse=FALSE) else
			read.gdsn(n)
		for (v1 in val1)
		{
			f <- createfn.gds("test.gds")
			n <- add.gdsn(f, "x", storage=st)
			append.gdsn(n, cvt(v1))
			sync.gds(f)
			# the first value continues the last one before sync.gds()
			append.gdsn(n, cvt(c(rep(tail(v1, 1L), 300L), val2)))
			file.copy("test.gds", "test2.gds", overwrite=TRUE)
			closefn.gds(f)

			f <- openfn.gds("test2.gds", readonly=FALSE, allow.error=TRUE)
			n <- index.gdsn(f, "x")
			checkEquals(get(n), cvt(v1), paste(st, "data before sync.gds()"))
			append.gdsn(n, cvt(1:9))
			append.gdsn(n, cvt(val2))
			for (k in 1:2)
			{
				checkEquals(get(n), cvt(c(v1, 1:9, val2)), paste(st, "appended", k))
				checkEquals(get(index.gdsn(f, "x"))[length(v1) + 1:9], cvt(1:9))
				checkEquals(as.vector(if (is.sparse.gdsn(n))
					read.gdsn(n, 131073L, 5L, .sparse=FALSE) else
					read.gdsn(n, 131073L, 5L)), cvt(c(v1, 1:9, val2)[131073:131077]),
					paste(st, "random access", k))
				closefn.gds(f)
				f <- openfn.gds("test2.gds")
				n <- index.gdsn(f, "x")
			}
			closefn.gds(f)
		}
	}
}


# sync.gds() saves all data
test.damaged.sync_write <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.damaged.sync_write <<<<\n")

	# a file being written cannot be copied on Windows
	if (.Platform$OS.type == "windows") return(invisible())

	on.exit({
		try(closefn.gds(f), silent=TRUE)
		try(closefn.gds(f2), silent=TRUE)
		unlink(c("test.gds", "test2.gds"), force=TRUE)
	})

	f <- createfn.gds("test.gds")
	n1 <- add.gdsn(f, "int", 1:10)
	n2 <- add.gdsn(f, "str", c("a", "b", "c"))
	n3 <- add.gdsn(f, "zero", c(1L, 0L, 0L), storage="sp.int32")
	sync.gds(f)
	write.gdsn(n1, 99L, start=5L, count=1L)
	write.gdsn(n2, "z", start=2L, count=1L)
	append.gdsn(n3, c(0L, 0L))
	read.gdsn(n3)
	sync.gds(f)
	file.copy("test.gds", "test2.gds", overwrite=TRUE)

	f2 <- openfn.gds("test2.gds")
	checkEquals(read.gdsn(index.gdsn(f2, "int")), c(1:4, 99L, 6:10), "integers")
	checkEquals(read.gdsn(index.gdsn(f2, "str")), c("a", "z", "c"), "strings")
	checkEquals(read.gdsn(index.gdsn(f2, "zero"), .sparse=FALSE),
		c(1L, 0L, 0L, 0L, 0L), "zeros at the end")
}


# the length of a string is damaged and very large
test.damaged.string_length <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.damaged.string_length <<<<\n")

	on.exit({
		try(closefn.gds(f), silent=TRUE)
		unlink("test.gds", force=TRUE)
	})

	s <- "ABCDEFGHIJKLMNO"
	for (st in c("string", "rle.string"))
	{
		f <- createfn.gds("test.gds")
		add.gdsn(f, "x", c("a", s, "b"), storage=st)
		closefn.gds(f)

		dat <- .read_file("test.gds")
		i <- grepRaw(s, dat, fixed=TRUE) - 1L
		checkEquals(as.integer(dat[i]), nchar(s), "the length of the string")
		dat[i + 0:6] <- as.raw(c(rep(255L, 6L), 1L))
		writeBin(dat, "test.gds")

		f <- openfn.gds("test.gds")
		n <- index.gdsn(f, "x")
		checkException(read.gdsn(n), paste(st, "damaged length"), silent=TRUE)
		checkEquals(read.gdsn(n, 1L, 1L), "a", paste(st, "undamaged string"))
		closefn.gds(f)
	}
}


# one checkpoint is damaged, and the last column is incomplete
test.damaged.checkpoint <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.damaged.checkpoint <<<<\n")

	on.exit({
		try(closefn.gds(f), silent=TRUE)
		unlink("test.gds", force=TRUE)
	})

	val <- rep(c(200L, 5L, 70000L), 70001L)[1:210002]
	for (st in c("vl_int", "string", "cstring"))
	{
		cvt <- if (grepl("string", st)) as.character else as.integer
		f <- createfn.gds("test.gds")
		n <- add.gdsn(f, "x", storage=st, valdim=c(3L, 0L))
		suppressWarnings(append.gdsn(n, cvt(val)))
		closefn.gds(f)
		f <- openfn.gds("test.gds")
		idx <- diagnosis.gds(index.gdsn(f, "x"))$index
		checkEquals(idx$total_size, 3*6, "three checkpoints")
		closefn.gds(f)

		dat <- .read_file("test.gds")
		for (k in 1:3)
		{
			d <- dat
			# the first byte of the k-th checkpoint
			pos <- cumsum(c(0, idx$chunk_size))
			i <- findInterval((k-1)*6, pos)
			i <- idx$chunk_offset[i] + (k-1)*6 - pos[i] + 1
			d[i] <- xor(d[i], as.raw(1L))
			writeBin(d, "test.gds")
			f <- openfn.gds("test.gds", readonly=FALSE)
			n <- index.gdsn(f, "x")
			# without a later checkpoint, it is unknown which one is damaged
			if (k < 3L)
				checkIdentical(as.vector(read.gdsn(n)), cvt(val[1:210000]), paste(st, k))
			append.gdsn(n, cvt(1:3))
			checkIdentical(as.vector(read.gdsn(n, c(1L, 70000L), c(3L, 2L))),
				cvt(c(val[209998:210000], 1:3)), paste(st, "appended", k))
			closefn.gds(f)
		}
	}
}

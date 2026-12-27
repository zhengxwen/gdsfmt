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

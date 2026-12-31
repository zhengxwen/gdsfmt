#############################################################
#
# DESCRIPTION: miscellaneous
#

library(RUnit)
library(digest)
library(tools)
library(gdsfmt)


#############################################################
#
# test functions
#

test.digest <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.digest <<<<\n")

	set.seed(1000)

	for (i in 1:10)
	{	 
		len <- sample.int(100000, 1)
		val <- as.raw(sample.int(256, len, replace=TRUE) - 1L)
		writeBin(val, con="test.bin")

		# cteate a GDS file
		f <- createfn.gds("test.gds")
		add.gdsn(f, "raw", val)
		closefn.gds(f)

		f <- openfn.gds("test.gds")
		hash1 <- unname(digest.gdsn(index.gdsn(f, "raw")))
		closefn.gds(f)

		# check with other program
		hash2 <- unname(md5sum("test.bin"))

		checkEquals(hash1, hash2, paste("md5 digest", i))
	}

	# delete the temporary files
	unlink(c("test.gds", "test.bin"), force=TRUE)
}


test.digest.sha384 <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.digest.sha384 <<<<\n")

	f <- createfn.gds("test.gds")
	n <- add.gdsn(f, "raw", charToRaw("abc"))
	checkEquals(unname(digest.gdsn(n, "sha384")), paste0(
		"cb00753f45a35e8bb5a03d699ac65007272c32ab0eded163",
		"1a8b605a43ff5bed8086072ba1e7cc2358baeca134c825a7"), "sha384 digest")
	closefn.gds(f)

	# delete the temporary file
	unlink("test.gds", force=TRUE)
}


test.digest.factor <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.digest.factor <<<<\n")

	set.seed(1000)

	for (i in 1:10)
	{	 
		f <- createfn.gds("test.gds")

		v <- sample.int(26, 10000, TRUE)
		v[sample.int(length(v), 10)] <- NA
		vv <- factor(v, labels=letters)

		n1 <- add.gdsn(f, "i1", vv)
		n2 <- add.gdsn(f, "i2", as.character(vv), check=FALSE)

		checkEquals(digest.gdsn(n1, action="Robject"),
			digest.gdsn(n2, action="Robject"), "md5 R object digest")

		closefn.gds(f)
	}

	# delete the temporary file
	unlink("test.gds", force=TRUE)
}


test.zip_block.concatenate <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.zip_block.concatenate <<<<\n")

	set.seed(1000)

	for (i in 1:10)
	{
		val <- sample.int(2^28, 500000, replace=TRUE)
		val2 <- sample.int(2^28, sample.int(256, 1), replace=TRUE)

		# cteate a GDS file
		f <- createfn.gds("test.gds")

		n1 <- add.gdsn(f, "int", val, compress="ZIP_RA:16K", closezip=TRUE)

		n2 <- add.gdsn(f, "int2", storage="int", compress="ZIP_RA:16K")
		append.gdsn(n2, n1)
		readmode.gdsn(n2)
		checkEquals(val, read.gdsn(n2), "concatenating compressed block (1)")

		n3 <- add.gdsn(f, "int3", storage="int", compress="ZIP_RA:16K")
		append.gdsn(n3, val2)
		append.gdsn(n3, n1)
		readmode.gdsn(n3)
		checkEquals(c(val2, val), read.gdsn(n3), "concatenating compressed block (2)")

		n4 <- add.gdsn(f, "int4", storage="int", compress="ZIP_RA:16K")
		append.gdsn(n4, n1)
		append.gdsn(n4, val2)
		append.gdsn(n4, n1)
		readmode.gdsn(n4)
		checkEquals(c(val, val2, val), read.gdsn(n4), "concatenating compressed block (3)")

		closefn.gds(f)
	}
}


test.zip_block_real16.concatenate <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.zip_block_real16.concatenate <<<<\n")

	set.seed(1000)

	for (i in 1:10)
	{
		val <- round(runif(500000), 4)
		val2 <- round(runif(sample.int(256, 1)), 4)

		# cteate a GDS file
		f <- createfn.gds("test.gds")

		n1 <- add.gdsn(f, "float", val, storage="packedreal16",
			compress="ZIP_RA:16K", closezip=TRUE)

		n2 <- add.gdsn(f, "float2", storage="packedreal16", compress="ZIP_RA:16K")
		append.gdsn(n2, n1)
		readmode.gdsn(n2)
		checkEquals(val, read.gdsn(n2), "concatenating compressed block (1)")

		n3 <- add.gdsn(f, "float3", storage="packedreal16", compress="ZIP_RA:16K")
		append.gdsn(n3, val2)
		append.gdsn(n3, n1)
		readmode.gdsn(n3)
		checkEquals(c(val2, val), read.gdsn(n3), "concatenating compressed block (2)")

		n4 <- add.gdsn(f, "float4", storage="packedreal16", compress="ZIP_RA:16K")
		append.gdsn(n4, n1)
		append.gdsn(n4, val2)
		append.gdsn(n4, n1)
		readmode.gdsn(n4)
		checkEquals(c(val, val2, val), read.gdsn(n4), "concatenating compressed block (3)")

		closefn.gds(f)
	}
}


test.lz4_block.concatenate <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.lz4_block.concatenate <<<<\n")

	set.seed(100)

	for (i in 1:10)
	{
		val <- sample.int(2^28, 500000, replace=TRUE)
		val2 <- sample.int(2^28, sample.int(256, 1), replace=TRUE)

		# cteate a GDS file
		f <- createfn.gds("test.gds")

		n1 <- add.gdsn(f, "int", val, compress="LZ4_RA:16K", closezip=TRUE)

		n2 <- add.gdsn(f, "int2", storage="int", compress="LZ4_RA:16K")
		append.gdsn(n2, n1)
		readmode.gdsn(n2)
		checkEquals(val, read.gdsn(n2), "concatenating compressed block (1)")

		n3 <- add.gdsn(f, "int3", storage="int", compress="LZ4_RA:16K")
		append.gdsn(n3, val2)
		append.gdsn(n3, n1)
		readmode.gdsn(n3)
		checkEquals(c(val2, val), read.gdsn(n3), "concatenating compressed block (2)")

		n4 <- add.gdsn(f, "int4", storage="int", compress="LZ4_RA:16K")
		append.gdsn(n4, n1)
		append.gdsn(n4, val2)
		append.gdsn(n4, n1)
		readmode.gdsn(n4)
		checkEquals(c(val, val2, val), read.gdsn(n4), "concatenating compressed block (3)")

		closefn.gds(f)
	}
}


test.lzma_block.concatenate <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.lzma_block.concatenate <<<<\n")

	set.seed(100)

	for (i in 1:10)
	{
		val <- sample.int(2^28, 500000, replace=TRUE)
		val2 <- sample.int(2^28, sample.int(256, 1), replace=TRUE)

		# cteate a GDS file
		f <- createfn.gds("test.gds")

		n1 <- add.gdsn(f, "int", val, compress="LZMA_RA:32K", closezip=TRUE)

		n2 <- add.gdsn(f, "int2", storage="int", compress="LZMA_RA:32K")
		append.gdsn(n2, n1)
		readmode.gdsn(n2)
		checkEquals(val, read.gdsn(n2), "concatenating compressed block (1)")

		n3 <- add.gdsn(f, "int3", storage="int", compress="LZMA_RA:32K")
		append.gdsn(n3, val2)
		append.gdsn(n3, n1)
		readmode.gdsn(n3)
		checkEquals(c(val2, val), read.gdsn(n3), "concatenating compressed block (2)")

		n4 <- add.gdsn(f, "int4", storage="int", compress="LZMA_RA:32K")
		append.gdsn(n4, n1)
		append.gdsn(n4, val2)
		append.gdsn(n4, n1)
		readmode.gdsn(n4)
		checkEquals(c(val, val2, val), read.gdsn(n4), "concatenating compressed block (3)")

		closefn.gds(f)
	}
}


test.string_block.concatenate <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.string_block.concatenate <<<<\n")

	on.exit({
		try(closefn.gds(f), silent=TRUE)
		try(closefn.gds(f2), silent=TRUE)
		unlink(c("test.gds", "test2.gds"), force=TRUE)
	})
	set.seed(1000)

	newval <- function(n)
	{
		sprintf("gene%05d|%s", sample.int(20000L, n, replace=TRUE),
			strrep("éx", sample.int(8L, n, replace=TRUE) - 1L))
	}
	sz <- function(node) objdesp.gdsn(node)$size

	# read all, then go backwards so that the offset index is consulted
	check <- function(node, val, msg)
	{
		checkIdentical(val, read.gdsn(node), msg)
		n <- length(val)
		i <- c(n - 2L, 131073L, 65537L, 65535L, sample.int(n - 2L, 5L), 1L)
		for (i in sort(unique(i[i <= n - 2L]), decreasing=TRUE))
		{
			checkIdentical(val[i + 0:2], read.gdsn(node, start=i, count=3L),
				paste(msg, "at", i))
		}
		sel <- rep(c(FALSE, TRUE, FALSE), length.out=n)
		checkIdentical(val[sel], readex.gdsn(node, sel), paste(msg, "readex"))
	}

	types <- c("string", "string16", "string32",
		"cstring", "cstring16", "cstring32")
	compress <- list(c("ZIP_RA:16K", "ZIP_RA:16K"), c("LZ4_RA:16K", "LZ4_RA:16K"),
		c("ZIP_RA:16K", "ZIP_RA:64K"), c("ZIP_RA:16K", ""),
		c("", "LZ4_RA:16K"), c("", ""), c("ZIP", "ZIP"))

	f <- createfn.gds("test.gds")
	f2 <- createfn.gds("test2.gds")
	ans <- list()
	for (st in types)
	{
		for (cp in compress)
		{
			nm <- paste(st, cp[1L], cp[2L])
			val <- newval(70000L)
			v1 <- newval(1000L); v2 <- newval(777L)
			src <- add.gdsn(f, paste(nm, "src"), val, storage=st,
				compress=cp[1L], closezip=TRUE)

			# the target holds data already, and is read before appending
			n1 <- add.gdsn(f, nm, v1, storage=st, compress=cp[2L])
			if (cp[2L] == "")
				checkIdentical(v1[2:4], read.gdsn(n1, start=2L, count=3L), nm)
			append.gdsn(n1, src)
			append.gdsn(n1, v2)
			append.gdsn(n1, src)
			readmode.gdsn(n1)
			ans[[nm]] <- c(v1, val, v2, val)
			check(n1, ans[[nm]], paste("append.gdsn()", nm))

			# to another file
			copyto.gdsn(f2, src, nm)
			check(index.gdsn(f2, nm), val, paste("copyto.gdsn()", nm))
			check(src, val, paste("source", nm))
		}

		# whole compressed blocks are carried over: a node compressed by
		# "ZIP_RA.fast" keeps its size in a "ZIP_RA.max" node, unless it is
		# small or allow.block=FALSE
		for (n in c(70000L, 30000L))
		{
			val <- newval(n)
			n1 <- add.gdsn(f, paste(st, n, "fast"), val, storage=st,
				compress="ZIP_RA.fast:16K", closezip=TRUE)
			n2 <- add.gdsn(f, paste(st, n, "max"), val, storage=st,
				compress="ZIP_RA.max:16K", closezip=TRUE)
			for (flag in c(TRUE, FALSE))
			{
				n3 <- add.gdsn(f, paste(st, n, flag), storage=st,
					compress="ZIP_RA.max:16K")
				append.gdsn(n3, n1, allow.block=flag)
				readmode.gdsn(n3)
				s <- paste0("append.gdsn(, allow.block=", flag, ") ", st, " ", n)
				checkIdentical(val, read.gdsn(n3), s)
				checkEquals(sz(if (flag && n >= 65536L) n1 else n2), sz(n3),
					paste(s, "size"))
			}
		}

		# a source still being written
		val <- newval(70000L)
		n1 <- add.gdsn(f, paste(st, "writing"), storage=st)
		append.gdsn(n1, val)
		n2 <- add.gdsn(f, paste(st, "from writing"), storage=st,
			compress="ZIP_RA:16K")
		append.gdsn(n2, n1)
		readmode.gdsn(n2)
		checkIdentical(val, read.gdsn(n2), paste(st, "source being written"))
		append.gdsn(n1, val[1:5])
		checkIdentical(c(val, val[1:5]), read.gdsn(n1), paste(st, "source being written"))
	}
	closefn.gds(f)
	closefn.gds(f2)

	# reopen
	f <- openfn.gds("test.gds")
	f2 <- openfn.gds("test2.gds")
	for (nm in names(ans))
		check(index.gdsn(f, nm), ans[[nm]], paste("reopen", nm))
	for (nm in names(ans))
		check(index.gdsn(f2, nm), read.gdsn(index.gdsn(f, paste(nm, "src"))),
			paste("reopen copyto.gdsn()", nm))
	closefn.gds(f)
	closefn.gds(f2)
}


test.block_append.position <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.block_append.position <<<<\n")

	on.exit({
		try(closefn.gds(f), silent=TRUE)
		unlink("test.gds", force=TRUE)
	})
	set.seed(1000)

	newval <- function(st, n)
	{
		switch(st,
			float64 = runif(n),
			bit2 = sample(0:3, n, replace=TRUE),
			packedreal16 = round(runif(n), 3),
			vl_int = sample(-1e6:1e6, n, replace=TRUE),
			sample.int(1e6, n, replace=TRUE))
	}

	f <- createfn.gds("test.gds")
	ans <- list()
	for (st in c("int32", "float64", "bit2", "packedreal16", "vl_int", "vl_uint"))
	{
		n1 <- add.gdsn(f, paste(st, "src"), newval(st, 70003L), storage=st)
		val <- read.gdsn(n1)

		# the target is read before a node is appended to it
		n2 <- add.gdsn(f, st, newval(st, 100001L), storage=st)
		val0 <- read.gdsn(n2)
		read.gdsn(n2, start=5L, count=10L)
		append.gdsn(n2, n1)
		append.gdsn(n2, val0[1:7])
		ans[[st]] <- c(val0, val, val0[1:7])
		checkIdentical(ans[[st]], read.gdsn(n2), paste(st, "read before appending"))
	}
	closefn.gds(f)

	f <- openfn.gds("test.gds")
	for (nm in names(ans))
		checkIdentical(ans[[nm]], read.gdsn(index.gdsn(f, nm)), paste("reopen", nm))
	closefn.gds(f)
}


test.self_reference <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.self_reference <<<<\n")

	on.exit({
		try(closefn.gds(f), silent=TRUE)
		unlink("test.gds", force=TRUE)
	})
	set.seed(1000)

	newval <- function(st, n)
	{
		switch(st,
			float64 = runif(n),
			bit2 = sample(0:3, n, replace=TRUE),
			string = as.character(sample.int(1e6, n, replace=TRUE)),
			sp.int32 = { v <- integer(n); v[seq(1L, n, by=7L)] <- 1L; v },
			sample.int(1e6, n, replace=TRUE))
	}

	f <- createfn.gds("test.gds")
	ans <- list()
	for (st in c("int32", "float64", "bit2", "vl_int", "string", "sp.int32"))
	{
		for (n in c(70003L, 10L))
		{
			nm <- paste(st, n)
			# append a node to itself
			n1 <- add.gdsn(f, paste(nm, "append"), newval(st, n), storage=st)
			val <- read.gdsn(n1, .sparse=FALSE)
			append.gdsn(n1, n1)
			ans[[paste(nm, "append")]] <- c(val, val)
			checkIdentical(c(val, val), read.gdsn(n1, .sparse=FALSE),
				paste("append.gdsn(x, x)", nm))

			# assign a node to itself
			n2 <- add.gdsn(f, paste(nm, "assign"), val, storage=st)
			assign.gdsn(n2, n2)
			ans[[paste(nm, "assign")]] <- val
			checkIdentical(val, read.gdsn(n2, .sparse=FALSE),
				paste("assign.gdsn(x, x)", nm))
		}
	}

	# copy a folder into itself or into one of its subfolders
	d <- addfolder.gdsn(f, "dir")
	add.gdsn(d, "x", 1:10)
	s <- addfolder.gdsn(d, "sub")
	checkException(copyto.gdsn(d, d, "copy"), silent=TRUE)
	checkException(copyto.gdsn(s, d, "copy"), silent=TRUE)
	checkEquals(c("x", "sub"), ls.gdsn(d), "copyto.gdsn() into itself")
	checkEquals(character(), ls.gdsn(s), "copyto.gdsn() into itself")
	closefn.gds(f)

	f <- openfn.gds("test.gds")
	for (nm in names(ans))
	{
		checkIdentical(ans[[nm]], read.gdsn(index.gdsn(f, nm), .sparse=FALSE),
			paste("reopen", nm))
	}
	closefn.gds(f)
}


test.moveto.into <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.moveto.into <<<<\n")

	on.exit(unlink("test.gds", force=TRUE))

	# create a GDS file with a node and a sub-folder
	f <- createfn.gds("test.gds")
	add.gdsn(f, "x", 1:10)
	addfolder.gdsn(f, "sub")
	addfolder.gdsn(f, "other")

	# successful cross-folder move
	moveto.gdsn(index.gdsn(f, "x"), index.gdsn(f, "sub"), relpos="into")
	checkTrue(!is.null(index.gdsn(f, "sub/x", silent=TRUE)),
		"moveto.gdsn(into): node should be at new location")
	checkTrue(is.null(index.gdsn(f, "x", silent=TRUE)),
		"moveto.gdsn(into): node should not be at old location")
	checkEquals(1:10, read.gdsn(index.gdsn(f, "sub/x")),
		"moveto.gdsn(into): data preserved")

	# loc.node must be a folder
	add.gdsn(f, "y", 11:20)
	checkException(
		moveto.gdsn(index.gdsn(f, "y"), index.gdsn(f, "sub/x"), relpos="into"),
		"moveto.gdsn(into): loc.node must be a folder",
		silent=TRUE)

	# duplicate name in destination should error (engine throws)
	add.gdsn(f, "x", 100:110)  # /x exists again
	checkException(
		moveto.gdsn(index.gdsn(f, "x"), index.gdsn(f, "sub"), relpos="into"),
		"moveto.gdsn(into): duplicate name should error",
		silent=TRUE)

	# moving folder into its own descendant should error
	addfolder.gdsn(index.gdsn(f, "sub"), "deep")
	checkException(
		moveto.gdsn(index.gdsn(f, "sub"), index.gdsn(f, "sub/deep"), relpos="into"),
		"moveto.gdsn(into): cannot move into descendant",
		silent=TRUE)

	# no-op when already a direct child of destination
	moveto.gdsn(index.gdsn(f, "sub/x"), index.gdsn(f, "sub"), relpos="into")
	checkTrue(!is.null(index.gdsn(f, "sub/x", silent=TRUE)),
		"moveto.gdsn(into): no-op when already in destination")

	closefn.gds(f)
}


test.virtual_folder.self_link <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.virtual_folder.self_link <<<<\n")

	on.exit(unlink(c("test.gds", "test2.gds"), force=TRUE))

	f <- createfn.gds("test2.gds")
	add.gdsn(f, "y", 1:5)
	closefn.gds(f)

	# links to the file itself, and to another file
	f <- createfn.gds("test.gds")
	add.gdsn(f, "x", 1:10)
	addfolder.gdsn(f, "self1", type="virtual", gds.fn="test.gds")
	addfolder.gdsn(f, "self2", type="virtual", gds.fn="./test.gds")
	addfolder.gdsn(f, "other", type="virtual", gds.fn="test2.gds")

	check <- function(f, msg)
	{
		for (nm in c("self1", "self2"))
		{
			d <- objdesp.gdsn(index.gdsn(f, nm))
			checkIdentical(d$good, FALSE, paste(msg, nm))
			checkTrue(grepl("links back", d$message), paste(msg, nm, "message"))
		}
		checkTrue(objdesp.gdsn(index.gdsn(f, "other"))$good, paste(msg, "other"))
		checkIdentical(read.gdsn(index.gdsn(f, "other/y")), 1:5,
			paste(msg, "read the other file"))
		checkIdentical(read.gdsn(index.gdsn(f, "x")), 1:10, paste(msg, "read"))
	}

	check(f, "new file")
	closefn.gds(f)
	f <- openfn.gds("test.gds")
	check(f, "read-only")
	# it should return, with an error
	checkException(ls.gdsn(f, recursive=TRUE), "ls.gdsn(recursive=TRUE)",
		silent=TRUE)
	closefn.gds(f)
}


test.stale_file_object <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.stale_file_object <<<<\n")

	on.exit({
		showfile.gds(closeall=TRUE, verbose=FALSE)
		unlink(c("test.gds", "test2.gds"), force=TRUE)
	})

	# the second file often gets the memory address of the first one
	for (i in 1:5)
	{
		f <- createfn.gds("test.gds")
		showfile.gds(closeall=TRUE, verbose=FALSE)
		f2 <- createfn.gds("test2.gds")
		n2 <- add.gdsn(f2, "x", 1:10)

		# the object of the closed file is not taken for the second file
		checkException(ls.gdsn(f), "list a closed file", silent=TRUE)
		checkException(add.gdsn(f, "y", 1), "write to a closed file", silent=TRUE)
		checkException(sync.gds(f), "synchronize a closed file", silent=TRUE)
		checkException(closefn.gds(f), "close a closed file", silent=TRUE)
		rm(f)
		gc()
		checkIdentical(1:10, read.gdsn(n2), "the second file is still open")
		checkIdentical("x", ls.gdsn(f2), "the second file is not changed")
		closefn.gds(f2)
	}
}


test.compression.keep_data <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.compression.keep_data <<<<\n")

	on.exit({
		try(closefn.gds(f), silent=TRUE)
		unlink(c("test.gds", "test.bin", "test2.bin"), force=TRUE)
	})
	set.seed(1000)

	val <- list(
		int32 = sample.int(1e6, 20001L, replace=TRUE),
		bit2 = sample(0:3, 20001L, replace=TRUE),
		string = as.character(sample.int(1e6, 20001L, replace=TRUE)),
		sp.int32 = sample(c(0L, 0L, 0L, 1:100), 20001L, replace=TRUE),
		rle.int32 = rep(sample.int(100, 20001L, replace=TRUE), length.out=20001L, each=3))
	raw <- as.raw(sample.int(256, 20001L, replace=TRUE) - 1L)
	writeBin(raw, "test.bin")
	getraw <- function(n)
	{
		getfile.gdsn(n, "test2.bin")
		readBin("test2.bin", "raw", 1e6)
	}

	f <- createfn.gds("test.gds")
	for (cp in c("ZIP", "ZIP_RA", "LZ4", "LZ4_RA", "LZMA_RA"))
	{
		for (st in names(val))
		{
			v <- val[[st]]
			# still in writing mode
			for (cp2 in c("", "ZIP_RA:16K"))
			{
				n <- add.gdsn(f, paste(cp, st, "writing", cp2), v, storage=st,
					compress=cp, closezip=FALSE)
				compression.gdsn(n, cp2)
				checkEquals(v, read.gdsn(n, .sparse=FALSE), paste(cp, st, "->", cp2))
			}
			# an invalid method, and then the node is saved by adding an attribute
			for (closezip in c(TRUE, FALSE))
			{
				n <- add.gdsn(f, paste(cp, st, "invalid", closezip), v, storage=st,
					compress=cp, closezip=closezip)
				checkException(compression.gdsn(n, "INVALID"),
					"invalid compression method", silent=TRUE)
				put.attr.gdsn(n, "attr", 1L)
			}
		}

		# a file
		n <- addfile.gdsn(f, paste(cp, "file"), "test.bin", compress="")
		compression.gdsn(n, cp)
		checkIdentical(raw, getraw(n), paste("file ->", cp))
		checkException(compression.gdsn(n, "INVALID"), silent=TRUE)
		compression.gdsn(n, "LZ4_RA:16K")
		checkIdentical(raw, getraw(n), paste("file", cp, "-> LZ4_RA"))
	}
	closefn.gds(f)

	f <- openfn.gds("test.gds")
	for (nm in ls.gdsn(f))
	{
		n <- index.gdsn(f, nm)
		if (grepl("file", nm))
			checkIdentical(raw, getraw(n), paste("reopen", nm))
		else
			checkEquals(val[[strsplit(nm, " ")[[1L]][2L]]],
				read.gdsn(n, .sparse=FALSE), paste("reopen", nm))
	}
	closefn.gds(f)
}


test.compression.nthread <- function()
{
	verbose <- options("test.verbose")$test.verbose
	if (verbose) cat("\n>>>> test.compression.nthread <<<<\n")

	on.exit(unlink(c("test.gds", "test2.gds"), force=TRUE))
	set.seed(1000)
	files <- setdiff(list.files(), c("test.gds", "test2.gds"))

	# multiple threads need at least 8MB before compression, except 'small';
	# repeated values are used, since they are compressed fast
	val <- list(
		int32 = rep(sample.int(1e6, 5003L), length.out=2200001L),
		string = rep(paste0("rs", sample.int(1e9, 1009L)), length.out=850001L),
		bit2 = rep(as.raw(sample(0:3, 10007L, replace=TRUE)), length.out=34000001L),
		sp.int32 = rep(sample(0:5, 5003L, replace=TRUE), length.out=2200001L),
		small = sample.int(1000L, 20001L, replace=TRUE))

	# create a file, recompress the node, and return the md5 of the file
	run <- function(nm, from, to, nthread)
	{
		msg <- paste0(nm, ", '", from, "' -> '", to, "', nthread=", nthread)
		v <- val[[nm]]
		check <- function(node)
		{
			checkIdentical(v, read.gdsn(node, .useraw=is.raw(v), .sparse=FALSE), msg)
			# random access
			for (i in rev(round(seq(1, length(v)-9, length.out=11))))
			{
				checkIdentical(v[i:(i+9)], read.gdsn(node, start=i, count=10L,
					.useraw=is.raw(v), .sparse=FALSE), paste(msg, "at", i))
			}
		}
		f <- createfn.gds("test.gds")
		on.exit(closefn.gds(f))
		n <- add.gdsn(f, "x", v, storage=if (nm=="small") "int32" else nm,
			compress=from, closezip=TRUE)
		compression.gdsn(n, to, nthread=nthread)
		check(n)
		closefn.gds(f)
		f <- openfn.gds("test.gds")
		check(index.gdsn(f, "x"))
		unname(md5sum("test.gds"))
	}

	for (x in list(c("int32", "", "ZIP_RA"), c("int32", "ZIP_RA.fast", "LZ4_RA"),
		c("int32", "LZ4_RA.fast", "LZMA_RA.fast"),
		c("string", "LZ4_RA.fast", "ZIP_RA"), c("bit2", "", "ZIP_RA"),
		c("sp.int32", "LZ4_RA.fast", "ZIP_RA"), c("small", "", "ZIP_RA")))
	{
		md5 <- sapply(c(1L, 2L, 4L), function(k) run(x[1L], x[2L], x[3L], k))
		msg <- paste(x, collapse=" ")
		# not depend on the number of threads if more than one
		checkIdentical(md5[2L], md5[3L], paste("nthread 2 and 4:", msg))
		# one thread is used if there are not enough data
		checkIdentical(x[1L]=="small", md5[1L]==md5[2L], paste("nthread 1 and 2:", msg))
	}

	# invalid arguments, and damaged data: the node is not changed
	f <- createfn.gds("test.gds")
	n <- add.gdsn(f, "x", val$int32, compress="LZMA_RA.fast", closezip=TRUE)
	for (k in list(0L, NA_integer_, 1:2, "2"))
		checkException(compression.gdsn(n, "LZ4_RA", nthread=k), silent=TRUE)
	checkException(compression.gdsn(n, "INVALID", nthread=2L), silent=TRUE)
	checkIdentical(val$int32, read.gdsn(n), "invalid arguments")
	closefn.gds(f)

	# LZMA has a checksum, so any damage is found
	b <- readBin("test.gds", "raw", file.size("test.gds"))
	i <- length(b) %/% 2L
	b[i:(i+100L)] <- as.raw(255L)
	writeBin(b, "test2.gds")
	f <- openfn.gds("test2.gds", readonly=FALSE)
	n <- index.gdsn(f, "x")
	cp <- objdesp.gdsn(n)[c("compress", "size")]
	checkException(compression.gdsn(n, "LZ4_RA", nthread=2L), silent=TRUE)
	checkIdentical(cp, objdesp.gdsn(n)[c("compress", "size")], "damaged data")
	checkIdentical(val$int32[1:1000], read.gdsn(n, start=1L, count=1000L), "damaged data")
	closefn.gds(f)

	# no temporary file is left
	checkIdentical(files, setdiff(list.files(), c("test.gds", "test2.gds")),
		"temporary files")
}

\name{sync.gds}
\alias{sync.gds}
\title{Synchronize a GDS file}
\description{
    Write the data cached in memory to disk.
}

\usage{
sync.gds(gdsfile)
}
\arguments{
    \item{gdsfile}{An object of class \code{\link{gds.class}}, a GDS file}
}
\details{
    For better performance, Data in a GDS file are usually cached in memory.
Keep in mind that the new file may not actually be written to disk, until
\code{\link{closefn.gds}} or \code{\link{sync.gds}} is called. Anyway, when
R shuts down, all GDS files created or opened would be automatically closed.

    A compressed node still in writing mode (see \code{\link{readmode.gdsn}})
is an exception: its compressed data are complete only after
\code{\link{readmode.gdsn}} or \code{\link{closefn.gds}} is called, and
\code{sync.gds} does not complete them. If R stops unexpectedly before that,
the data of this node cannot be read from the file, while the other nodes can
still be read. To keep the node readable in such a case, call
\code{\link{readmode.gdsn}} on it before \code{sync.gds}; no more data can be
appended to it afterwards, unless it is decompressed by
\code{\link{compression.gdsn}(node, compress="")}.
}
\value{
    None.
}

\author{Xiuwen Zheng}
\seealso{
    \code{\link{createfn.gds}}, \code{\link{openfn.gds}},
    \code{\link{readmode.gdsn}}
}

\examples{
options(gds.verbose=TRUE)

# cteate a GDS file
f <- createfn.gds("test.gds")

node <- add.gdsn(f, "int", val=1:10000)
put.attr.gdsn(node, "missing.value", 10000)
f

sync.gds(f)

get.attr.gdsn(node)

# close the GDS file
closefn.gds(f)


# delete the temporary file
unlink("test.gds", force=TRUE)
}

\keyword{GDS}
\keyword{utilities}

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
is also saved, and more data can be appended to it afterwards. If R stops
unexpectedly later, the node has the data added before the last call of
\code{sync.gds}; if its values do not use whole bytes (e.g., "bit2"), the last
few values, or the last column of a matrix, may be missing. The file may have to
be opened by \code{\link{openfn.gds}(, allow.error=TRUE)} in such a case.
Calling \code{sync.gds} often, e.g., each time after appending a few values,
makes the compressed data larger, since the data cannot be compressed together.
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

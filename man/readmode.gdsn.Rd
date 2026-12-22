\name{readmode.gdsn}
\alias{readmode.gdsn}
\title{Switch to read mode in the compression settings}
\description{
    Switch to read mode for a GDS node with respect to its compression
settings.
}

\usage{
readmode.gdsn(node)
}
\arguments{
    \item{node}{an object of class \code{\link{gdsn.class}}, a GDS node}
}
\details{
    After the compressed data field is created, it is in writing mode.
Users can add new data to the compressed data field, but can not read data
from the data field. Users have to call \code{readmode.gdsn} to finish
writing, before reading any data from the compressed data field.

    Once switch to the read mode, users can not add more data to the data
field. If users would like to append more data or modify the data field,
please call \code{compression.gdsn(node, compress="")} to decompress data
first.

    In writing mode, the compressed data in the file are complete only after
\code{readmode.gdsn} or \code{\link{closefn.gds}} is called, even if
\code{\link{sync.gds}} has been called. If R stops unexpectedly before that,
the data of the node cannot be read from the file. Calling
\code{readmode.gdsn} once all data have been added avoids this.
}
\value{
    Return \code{node}.
}

\author{Xiuwen Zheng}
\seealso{
    \code{\link{compression.gdsn}}, \code{\link{add.gdsn}},
    \code{\link{sync.gds}}
}

\examples{
# cteate a GDS file
f <- createfn.gds("test.gds")

# commom types
n <- add.gdsn(f, "int", val=1:100, compress="ZIP")

# you can not read the variable "int" because of writing mode
# read.gdsn(n)

readmode.gdsn(n)

# now you can read "int"
read.gdsn(n)

# close the GDS file
closefn.gds(f)


# delete the temporary file
unlink("test.gds", force=TRUE)
}

\keyword{GDS}
\keyword{utilities}

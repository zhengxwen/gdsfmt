\name{bitmask.gdsn}
\alias{bitmask.gdsn}
\title{Masks of a sparse bit matrix}
\description{
    Find the bits which are the same in most columns of a sparse bit matrix, and
store the columns relative to them.
}

\usage{
bitmask.gdsn(node, min.row=64L)
}
\arguments{
    \item{node}{an object of class \code{\link{gdsn.class}}, the storage mode
        should be "sp.bit1"}
    \item{min.row}{a mask is used only if it saves the bytes of at least
        \code{min.row} dense columns}
}
\details{
    Some elements could be one in most columns of a region, e.g., the missing
flag of the second allele of males on chromosome X. These elements are saved
once in a mask, and each column which has a similar pattern stores the
different elements only. There can be several masks in a GDS node, and a column
uses the one with the fewest bytes, or no mask.

    The function scans all data to find the masks. If there is any, the data are
written again to a new GDS node which replaces the old one, and \code{node}
refers to the new node. Please call \code{\link{cleanup.gds}} after closing the
file to remove the unused space. The values of the matrix are not changed, and
nothing is done if no mask is useful or \code{node} has masks already.
}
\value{
    Return the number of masks in \code{node} (invisible).
}

\author{Xiuwen Zheng}
\seealso{
    \code{\link{add.gdsn}}, \code{\link{is.sparse.gdsn}}
}

\examples{
# cteate a GDS file
f <- createfn.gds("test.gds")

# the first 30 rows are always one, except a few elements
m <- matrix(0L, nrow=100, ncol=500)
m[1:30, ] <- 1L
m[cbind(sample(100, 200, TRUE), sample(500, 200, TRUE))] <- 1L

(n <- add.gdsn(f, "mat", m, storage="sp.bit1"))
objdesp.gdsn(n)$size

print(bitmask.gdsn(n))
objdesp.gdsn(n)$size

all(read.gdsn(n, .sparse=FALSE) == m)

# close the GDS file
closefn.gds(f)


# delete the temporary file
unlink("test.gds", force=TRUE)
}

\keyword{GDS}
\keyword{utilities}

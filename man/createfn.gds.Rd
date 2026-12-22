\name{createfn.gds}
\alias{createfn.gds}
\title{Create a GDS file}
\description{
    Create a new CoreArray Genomic Data Structure (GDS) file.
}

\usage{
createfn.gds(filename, allow.duplicate=FALSE, use.abspath=TRUE)
}
\arguments{
    \item{filename}{the file name of a new GDS file to be created}
    \item{allow.duplicate}{if \code{TRUE}, it is allowed to open a GDS file
        with read-only mode when it has been opened in the same R session}
    \item{use.abspath}{if \code{TRUE}, 'filename' of the gds.class object is
        set to be the absolute path}
}
\details{
    Keep in mind that the new file may not actually be written to disk until
\code{\link{closefn.gds}} or \code{\link{sync.gds}} is called.

    The file is closed automatically when the returned object is garbage
collected, even if GDS nodes obtained from it (e.g., by
\code{\link{add.gdsn}}) are still in use, and these nodes become invalid.
Keep the returned object while using its nodes, or close the file by
\code{\link{closefn.gds}}.
}
\value{
    Return an object of class \code{\link{gds.class}}:
    \item{filename}{the file name to be created}
    \item{id}{internal file id}
    \item{root}{an object of class \code{\link{gdsn.class}},
        the root of hierachical structure}
    \item{readonly}{whether it is read-only or not}
}

\author{Xiuwen Zheng}
\seealso{
    \code{\link{openfn.gds}}, \code{\link{closefn.gds}}
}

\examples{
# cteate a GDS file
f <- createfn.gds("test.gds")

# add a list to "test.gds"
node <- add.gdsn(f, val=list(x=c(1,2), y=c("T", "B", "C"), z=TRUE))

f

# close the GDS file
closefn.gds(f)


# delete the temporary file
unlink("test.gds", force=TRUE)
}

\keyword{GDS}
\keyword{utilities}

# Third-party sources

This directory contains vendored third-party code used by the build.

- `fftw3/` - FFTW 3 source tree, built as a static library by the top-level
  CMake project with threads, OpenMP and Fortran disabled. The application
  does not require a system FFTW installation. Its CMake minimum was raised
  to 3.5 so it configures with CMake 4 and newer.

See the upstream license files inside each component before redistributing
modified sources.

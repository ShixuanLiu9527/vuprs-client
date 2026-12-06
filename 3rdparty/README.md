# Third-party sources

This directory contains vendored third-party code used by the build.

- `fftw3/` - FFTW 3 source tree, built as a static library by the top-level
  CMake project with threads, OpenMP and Fortran disabled. The application
  does not require a system FFTW installation.

See the upstream license files inside each component before redistributing
modified sources.

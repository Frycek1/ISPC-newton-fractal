# Newton Fractal Generator (ISPC)

<img width="796" height="794" alt="Newton fractal for z^5 - 1" src="https://github.com/user-attachments/assets/dc67805f-4d7f-4786-a076-ce72ba023e41" />

A Newton fractal renderer written in C++, with the per-pixel work done by a
kernel written in [ISPC](https://ispc.github.io/) (Intel Implicit SPMD Program
Compiler). ISPC compiles a scalar-looking program into SIMD code, so every
SIMD lane of the CPU computes a different pixel. The kernel is built for
SSE4, AVX2 and AVX-512, and the program picks the widest one the CPU supports
at run time.

## How it works

The program draws the basins of attraction of Newton's method for

$$f(z) = z^n - 1, \qquad f'(z) = n z^{n-1}$$

The roots are the n-th roots of unity, $e^{2\pi i k / n}$, computed once on the
host. Every pixel is mapped to a starting point $z_0$ in the complex plane
(the view is $[-5, 5]^2$, widened to keep the image aspect ratio) and iterated
with

$$z_{k+1} = z_k - \frac{f(z_k)}{f'(z_k)} = z_k - \frac{z_k^n - 1}{n z_k^{n-1}}$$

$z^{n-1}$ is computed with exponentiation by squaring, so one step costs
$O(\log n)$ complex multiplications. Iteration stops when $z$ is within $10^{-3}$
of a root, when $f'(z)$ is close to zero, or after the iteration limit. A pixel
that never converges is assigned to the nearest root and drawn black.

Coloring is done in HSV: the hue is the root the point converged to
($360^\circ / n$ per root) and the brightness is $1 - \sqrt{k / k_{max}}$, so
points that converge quickly are bright and the basin boundaries, where
convergence is slow and chaotic, are dark.

### Mapping to SIMD

`fractal_ispc` is an exported ISPC function called from C++ with the view, the
image size and the root table. A `foreach` over all pixels splits the image
into gangs of 4, 8 or 16 program instances (one per SIMD lane, depending on
the target). Everything shared by the whole gang (the root table, the polynomial
degree, the iteration limit and the loop over roots) is `uniform`, so it lives
in scalar registers and the root lookups are broadcasts instead of gathers.
Only the per-pixel complex numbers are `varying`. Lanes that converge early are
masked off, and the gang keeps going until all its lanes have finished, which
is why pixels next to a basin boundary cost the most.

## Building

Requirements: CMake 3.19 or newer (it has native ISPC support), a C++17
compiler and the [ISPC compiler](https://github.com/ispc/ispc/releases) on
`PATH` (or pass `-DCMAKE_ISPC_COMPILER=/path/to/ispc`).

```bash
cmake -S . -B build
cmake --build build --config Release
```

The executable is `build/fractal` (`build\Release\fractal.exe` with Visual
Studio). By default the kernel is compiled for `sse4-i32x4`, `avx2-i32x8` and
`avx512skx-x16`. To build for a single target:

```bash
cmake -S . -B build -DFRACTAL_ISPC_TARGETS=avx2-i32x8
```

## Usage

```bash
./fractal [options]
```

| Flag | Description | Default |
| :--- | :--- | :--- |
| `-n`, `--power` | Degree of the polynomial $z^n - 1$ | `5` |
| `-i`, `--max-iterations` | Maximum number of Newton iterations per pixel | `50` |
| `-W`, `--width` | Image width in pixels | `800` |
| `-H`, `--height` | Image height in pixels | `600` |
| `-o`, `--output` | Output file, PPM format (`.ppm` is added if missing) | `fractal.ppm` |
| `--help` | Show usage and exit | |

The program prints the time spent in the ISPC kernel and writes a binary PPM
image (P6), which GIMP, IrfanView and most image viewers can open.

## Performance

Time spent in the kernel for a 3840x2160 image, median of 9 runs, single
thread (the kernel does not use ISPC tasks).

Hardware and software: Intel Xeon @ 2.10 GHz (cloud VM, 4 vCPUs, AVX-512),
Ubuntu 24.04, GCC 13.3, ISPC 1.25.3, Release build.

| ISPC target | Lanes | `-n 5 -i 50` | `-n 8 -i 100` |
| :--- | ---: | ---: | ---: |
| `sse4-i32x4` | 4 | 661 ms | 1437 ms |
| `avx2-i32x8` | 8 | 397 ms | 837 ms |
| `avx512skx-x16` | 16 | 243 ms | 575 ms |
| all three, runtime dispatch | 16 | 244 ms | 568 ms |

Going from 4 to 8 lanes gives about 1.7x and from 4 to 16 lanes 2.5x to 2.7x.
Scaling is below linear because lanes in the same gang wait for the slowest
pixel, and on boundaries neighbouring pixels need very different iteration
counts. Making the root loop and the power `uniform` (they were `varying`
before) made the kernel 6 to 18% faster, depending on the target and the
parameters.

To reproduce:

```bash
./build/fractal -n 5 -i 50 -W 3840 -H 2160
```

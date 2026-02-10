# Newton Fractal Generator (ISPC)

<img width="796" height="794" alt="image" src="https://github.com/user-attachments/assets/dc67805f-4d7f-4786-a076-ce72ba023e41" />

## Overview

This project is a **Newton Fractal** generator implemented in **C++** and accelerated using **ISPC (Intel Implicit SPMD Program Compiler)**.

### Build and compilation
To build this project, you need the **ISPC compiler** and a C++ compiler
```bash
ispc fractal.ispc -o fractal_ispc.o -h fractal_ispc.h --target=avx2-i32x8
```
## Usage
```bash
.\fractal.exe [options]
```
| Flag | Description | Default |
| :--- | :--- | :--- |
| `-n`, `--power` | The degree of the polynomial ($z^n - 1$). | `5` |
| `-i`, `--max-iterations` | Maximum number of Newton-Raphson iterations per pixel. | `50` |
| `-W`, `--width` | Output image width in pixels. | `800` |
| `-H`, `--height` | Output image height in pixels. | `600` |
| `-o`, `--output` | The output filename (saves in PPM format). | `fractal.ppm` |
| `--help` | Displays usage information and exits. | - |

## The Math

The program renders the attraction basins for the roots of the polynomial:
$$f(z) = z^n - 1$$

Using the Newton-Raphson method:
$$z_{k+1} = z_k - \frac{f(z_k)}{f'(z_k)}$$

Pixels are colored based on:
1.  **Hue:** Which root the point converged to.
2.  **Value/Brightness:** How fast it converged (number of iterations).



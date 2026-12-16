[![GitHub release (latest by date including pre-releases)](https://img.shields.io/github/v/release/ARM-software/CMSIS-DSP?include_prereleases)](https://github.com/ARM-software/CMSIS-DSP/releases/latest) [![GitHub](https://img.shields.io/github/license/ARM-software/CMSIS-DSP)](https://github.com/ARM-software/CMSIS-DSP/blob/main/LICENSE) [![C Tests](https://img.shields.io/github/actions/workflow/status/ARM-software/CMSIS-DSP/runtest.yaml?logo=arm&logoColor=0091bd&label=C%20Cortex-M%20Tests)](https://github.com/ARM-software/CMSIS-DSP/actions/workflows/runtest.yaml) [![CPP Tests](https://img.shields.io/github/actions/workflow/status/ARM-software/CMSIS-DSP/runcpptest.yaml?logo=arm&logoColor=0091bd&label=CPP%20Cortex-M%20Tests)](https://github.com/ARM-software/CMSIS-DSP/actions/workflows/runcpptest.yaml) [![Neon Tests](https://img.shields.io/github/actions/workflow/status/ARM-software/CMSIS-DSP/runneontest.yaml?logo=arm&logoColor=0091bd&label=C%20Cortex-A%20Tests)](https://github.com/ARM-software/CMSIS-DSP/actions/workflows/runneontest.yaml)

# CMSIS-DSP

## About

CMSIS-DSP is an optimized compute library for embedded systems (DSP is in the name for legacy reasons).

It provides optimized compute kernels for Cortex-M and for Cortex-A.

Different variants are available according to the core and most of the functions are using a vectorized version when the Helium or Neon extension is available.

This repository contains the CMSIS-DSP library and several other projects:

* Test framework for bare metal Cortex-M or Cortex-A
* Examples for bare metal Cortex-M
* PythonWrapper

You don't need any of the other projects to build and use CMSIS-DSP library. Building the other projects may require installation of other libraries (CMSIS), other tools (Arm Virtual Hardware) or CMSIS build tools.

## Warning

Compute kernels of CMSIS-DSP are designed to be used in specific
conditions but do not test for those conditions.
It is the responsibility of the algorithm developed on top of
the CMSIS-DSP functions to ensure that they are used in the right conditions.

Adding checks in all CMSIS-DSP functions to ensure they are used
in the right way would have a performance impact and would
contradict the goal of the library that is to provide
efficient compute kernels.

If you use some CMSIS-DSP functions in the
wrong way, not respecting the documented
conditions, you may have crashes, out of array accesses ...



### CMSIS-DSP Kernels

Kernels provided by CMSIS-DSP (list not exhaustive):

* Basic mathematics (real, complex, quaternion, linear algebra, fast math functions)
* DSP (filtering)
* Transforms (FFT, MFCC, DCT)
* Statistics 
* Classical ML (Support Vector Machine, Distance functions for clustering ...)

Kernels are provided with several datatypes : f64, f32, f16, q31, q15, q7.

### C++ API (DSP++)

DSP++ provides a higher-level C++ API for combining existing CMSIS-DSP kernels into new algorithms while keeping good performance. Its loop fusion feature can combine several operations into a single loop, avoiding temporary arrays and repeated passes over the data.

DSP++ is entirely optional and header-only: it requires no separate library build. Applications using only the C API are unaffected: no code or build changes are needed, and the extension adds no code size, memory or runtime overhead.

**DSP++ is currently unsupported in builds with `ARM_MATH_NEON` enabled.** On Cortex-A, enabling this macro to benefit from Neon in the C API also affects DSP++: its incomplete Neon implementation can cause compilation errors, with no automatic scalar fallback. Applications using only the C API can continue to use Neon normally.

The C++ API headers are in `dsppp/Include` and are included in the CMSIS-DSP pack starting with version 1.18.0. See the [DSP++ introduction](https://arm-software.github.io/CMSIS-DSP/dsppp_intro.html) for an example.

### Experimental autodiff extension

Built on DSP++, the automatic differentiation (autodiff) extension is **experimental** and is not a new ML framework. Its focus is on-device fine-tuning using a subset of existing CMSIS-DSP kernels. See the [autodiff introduction](https://arm-software.github.io/CMSIS-DSP/autodiff_introduction.html) to learn more.

### Python wrapper

A [PythonWrapper](https://pypi.org/project/cmsisdsp/) is also available and can be installed with:

`pip install cmsisdsp`

With this wrapper you can design your algorithm in Python using an API as close as possible to the C API. The wrapper is compatible with NumPy. The wrapper is supporting fixed point arithmetic. This wrapper works in google colab.

The goal is to make it easier to move from a design to a final implementation in C.

## Support / Contact

For any questions or to reach the CMSIS-DSP  team, please create a new issue in https://github.com/ARM-software/CMSIS-DSP/issues

## Table of  content

* [Building for speed](#building-for-speed)
  * [Options to use](#options-to-use)
  * [Options to avoid](#options-to-avoid)
* [Half float support](#half-float-support)
* [How to build](#how-to-build)
  * [How to build with MDK or Open CMSIS-Pack](#how-to-build-with-mdk-or-open-cmsis-pack)
  * [How to build with Make](#how-to-build-with-make)
  * [How to build with cmake](#how-to-build-with-cmake)
  * [How to install as a cmake package](#how-to-install-as-a-cmake-package)
  * [How to build with Zephyr](#how-to-build-with-zephyr)
  * [How to build with any other build system](#how-to-build-with-any-other-build-system)
  * [How to build for Neon and aarch64](#how-to-build-for-aarch64)
* [Code size](#code-size)
* [Folders and files](#folders-and-files)
  * [Folders](#folders)
  * [Files](#files)

## Building for speed

CMSIS-DSP is used when you need performance. As consequence CMSIS-DSP should be compiled with the options giving the best performance:

### Options to use

* `-O3 -ffast-math` must be used for best performances.
* When using Helium it is strongly advised to use `-O3 -ffast-math`
* `GCC` is currently not giving good performances when targeting Helium. You should use the Arm compiler

When float are used, then the fpu should be selected to ensure that the compiler is not using a software float emulation.

When building with Helium support, it will be automatically detected by CMSIS-DSP. For Neon, it is not the case and you must enable the option `-DARM_MATH_NEON` for the C compilation. With `cmake` this option is controlled with `-DNEON=ON`.

* `-DLOOPUNROLL=ON` can also be used when compiling with cmake
* It corresponds to the C options `-DARM_MATH_LOOPUNROLL`

Compilers are doing unrolling. So this option may not be needed but it is highly dependent on the compiler. With some compilers, this option is needed to get better performances.

Speed of memory is important. If you can map the data and the constant tables used by CMSIS-DSP in `DTCM` memory then it is better. If you have a cache, enable it.

### Options to avoid

* `-fno-builtin`
* `-ffreestanding` because it enables previous options

The library is doing some type [punning](https://en.wikipedia.org/wiki/Type_punning) to process word 32 from memory as a pair of `q15` or a quadruple of `q7`.  Those type manipulations are done through `memcpy` functions. Most compilers should be able to optimize out those function calls when the length to copy is small (4 bytes).

This optimization will **not** occur when `-fno-builtin` is used and it will have a **very bad** impact on the performances.

Some compiler may also require the use of option `-munaligned-access` to specify that unaligned accesses are used.

## Half float support

`f16` data type (half float) has been added to the library. It is useful only if your Cortex has some half float hardware acceleration (for instance with Helium extension). If you don't need `f16`, you should disable it since it may cause compilation problems. Just define `-DDISABLEFLOAT16` when building.

## How to build

You can build CMSIS-DSP with the open CMSIS-Pack, or cmake, or Makefile and it is also easy to build if you use any other build tool.

### How to build with MDK or Open CMSIS-Pack

The standard way to build is by using the CMSIS pack technology. CMSIS-DSP is available as a pack.

You can use [CMSIS-Toolbox](https://open-cmsis-pack.github.io/cmsis-toolbox/) or any of the [Arm Keil IDEs](https://www.keil.arm.com/)

If you want to build the `FFT` example for the `Corstone-300` virtual hardware platform, you could just do:

`cbuild -O cprj examples_ac6.csolution.yml --update-rte -r --toolchain AC6 -c fftbin.Release+VHT-Corstone-300"`

from the `Examples/cmsis_build` folder and assuming the command line tools and the needed packs have been installed.

### How to build with Make

There is an example `Makefile` in `Source`.

In each source folder (like `BasicMathFunctions`), you'll see files with no `_datatype` suffix (like `BasicMathFunctions.c` and `BasicMathFunctionsF16.c`).

Those files are all you need in your makefile. They are including all other C files from the source folders.

Then, for the includes you'll need to add the paths: `Include`, `PrivateInclude` and, since there is a dependency to CMSIS Core, `Core/Include` from `CMSIS_5/CMSIS`.

If you are building for `Cortex-A` and want to use Neon, you'll also need to include `ComputeLibrary/Include` and the source file in `ComputeLibrary/Source`.

### How to build with cmake

Create a `CMakeLists.txt` and inside add a project.

Add CMSIS-DSP as a subdirectory. The variable `CMSISDSP` is the path to the CMSIS-DSP repository in below example.

```cmake
cmake_minimum_required (VERSION 3.14)

# Define the project
project (testcmsisdsp VERSION 0.1)

add_subdirectory(${CMSISDSP}/Source bin_dsp)
```

CMSIS-DSP is dependent on the CMSIS Core includes. So, you should define `CMSISCORE` on the cmake command line. The path used by CMSIS-DSP will be `${CMSISCORE}/Include`.

You should also set the compilation options to use to build the library.

If you build for Helium, you should use any of the option `MVEF`, `MVEI` or `HELIUM`.

If you build for Neon, use `NEON` and/or `NEONEXPERIMENTAL`.

#### Launching the build

Once cmake has generated the makefiles, you can use a GNU Make to build.

    make VERBOSE=1

### How to install as a cmake package

CMSIS-DSP can be installed as a cmake package for host builds on Windows, macOS, or Linux. Set `CMAKE_INSTALL_PREFIX` to the folder where the package must be installed. The installed package exports the target `CMSISDSP::CMSISDSP`. Headers are installed below `include/CMSIS-DSP` to avoid conflicts with other packages, but applications still include CMSIS-DSP headers with `#include "arm_math.h"` when linking with `CMSISDSP::CMSISDSP`. Package installation is disabled when `CMSISCORE` is set, since `CMSISCORE` is used for Cortex-M builds normally handled by CMSIS Toolbox or Zephyr.

For maximum performance on an Arm host with Neon, build in `Release`, enable `HOST` and `NEON`, and use `-O3 -ffast-math`:

```bash
cmake -S . -B build-cmsisdsp-neon \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX=/path/to/cmsis-dsp-install \
  -DHOST=ON \
  -DNEON=ON \
  -DCMAKE_C_FLAGS_RELEASE="-O3 -ffast-math"

cmake --build build-cmsisdsp-neon
cmake --install build-cmsisdsp-neon
```

For Windows or x86 host builds, do not enable `NEON`. `HOST=ON` removes the dependency on CMSIS Core intrinsics for host compilers. If float16 support is not needed, `DISABLEFLOAT16=ON` can avoid compiler support issues.

On Linux or macOS x86:

```bash
cmake -S . -B build-cmsisdsp-host \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX=/path/to/cmsis-dsp-install \
  -DHOST=ON \
  -DDISABLEFLOAT16=ON \
  -DCMAKE_C_FLAGS_RELEASE="-O3 -ffast-math"

cmake --build build-cmsisdsp-host
cmake --install build-cmsisdsp-host
```

On Windows with Visual Studio:

```powershell
cmake -S . -B build-cmsisdsp-host `
  -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_INSTALL_PREFIX=C:\cmsis-dsp-install `
  -DHOST=ON `
  -DDISABLEFLOAT16=ON `
  -DCMAKE_C_FLAGS_RELEASE="/O2 /fp:fast"

cmake --build build-cmsisdsp-host --config Release
cmake --install build-cmsisdsp-host --config Release
```

For MSVC, `/O2 /fp:fast` is the equivalent high-performance setting to `-O3 -ffast-math`.

An application can then use the installed package with:

```cmake
find_package(CMSISDSP CONFIG REQUIRED)
target_link_libraries(my_application PRIVATE CMSISDSP::CMSISDSP)
```

The package also installs the DSP++ headers. Linking to `CMSISDSP::CMSISDSP` makes headers such as `dsppp/algorithms.hpp` available through the same include path. When using `add_subdirectory`, the target also exposes `dsppp/Include` from the source tree.

To request a particular version, use, for example, `find_package(CMSISDSP 1.18.0 CONFIG REQUIRED)`. The package accepts requests with the same major and minor version and a patch version no newer than the installed package (`SameMinorVersion`). Add `EXACT` to require an exact version.

CMake detects the version from the latest reachable release tag matching `v<major>.<minor>.<patch>` using `git describe --tags --abbrev=0`. Prerelease tags are excluded. This follows the checked-out commit's history, so a tag on an unrelated branch does not change the package version. If Git or suitable tags are unavailable (including source archives and shallow clones without release tags), it uses the release fallback in `cmake/CMSISDSPVersion.cmake`, currently `1.18.0`. This fallback must be updated for each release. Packagers can set `-DCMSISDSP_VERSION=1.18.0` to override detection.

Configure the application with `CMAKE_PREFIX_PATH` pointing to the install folder:

```bash
cmake -S my_application -B build-my-application -DCMAKE_PREFIX_PATH=/path/to/cmsis-dsp-install
```

If the package is not needed, pass `-DCMSISDSP_INSTALL=OFF` when configuring CMSIS-DSP.

### How to build with Zephyr

Add this to your west file:

```
- name: cmsis-dsp
      url: https://github.com/ARM-software/CMSIS-DSP
      revision: main
      path: modules/lib/cmsis-dsp
```

### How to build with any other build system

You need the following folders:

* Source
* Include
* PrivateInclude
* ComputeLibrary (only if you target Neon)
* Ne10 (only if you target Neon)

In `Source` subfolders, you may either build all of the source file with a datatype suffix (like `_f32.c`), or just compile the files without a datatype suffix. For instance for `BasicMathFunctions`, you can build all the C files except `BasicMathFunctions.c` and `BasicMathFunctionsF16.c`, or you can just build those two files (they are including all of the other C files of the folder).

`f16` files are not mandatory. You can build with `-DDISABLEFLOAT16`

### How to build for Neon and aarch64

The intrinsics defined in `Core_A/Include` are not available on recent Cortex-A processors.

But you can still build for those Cortex-A cores and benefit from the Neon intrinsics.

You need to build with `-D__GNUC_PYTHON__` on the compiler command line. This flag was introduced for building the Python wrapper and is disabling the use of CMSIS Core includes.

When this flag is enabled, CMSIS-DSP is defining a few macros used in the library for compiler portability:

```C
#define  __ALIGNED(x) __attribute__((aligned(x)))
#define __STATIC_FORCEINLINE static inline __attribute__((always_inline)) 
#define __STATIC_INLINE static inline
```

If the compiler you are using is requiring different definitions, you can add them to `arm_math_types.h` in the `Include` folder of the library. MSVC and XCode are already supported and in those case, you don't need to define `-D__GNUC_PYTHON__`

Then, you need to define `-DARM_MATH_NEON`

For cmake the equivalent options are:

* `-DHOST=ON`
* `-DNEON=ON`

cmake is automatically including the `ComputeLibrary` folder. If you are using a different build, you need to include this folder too to build with Neon support.

Some APIs are a different on Neon:

* CFFT and RFFT F32 have different APIs. They are no more in-place and require use of an additional temporary buffer
* MFCC F32 requires the use of a second temporary buffer

See the Doxygen documentation for the size of those additional buffers. You can also look at the tests in `Testing/Source/Tests` to see how to use the functions.

## Code size

Previous versions of the library were using compilation directives to control the code size. It was too complex and not available in case CMSIS-DSP is only delivered as a static library.

Now, the library relies again on the linker to do the code size optimization. But, this implies some constraints on the code you write and new functions had to be introduced.

If you know the size of your FFT in advance, use initializations functions like `arm_cfft_init_64_f32` instead of using the generic initialization functions `arm_cfft_init_f32`. Using the generic function will prevent the linker from being able to deduce which functions and tables must be kept for the FFT and everything will be included.

There are similar functions for RFFT, MFCC ...

If the flag `ARM_DSP_CONFIG_TABLES` is still set, you'll now get a compilation error to remind you that this flag no more have any effect on code size and that you may have to rework the initializations.

## Folders and files

The only folders required to build and use CMSIS-DSP Library are:

* Source
* Include
* PrivateInclude
* ComputeLibrary (only when using Neon)
* dsppp/Include (when using the C++ API)

Other folders are part of different projects, tests or examples.

### Folders

* cmsisdsp
  * Required to build the CMSIS-DSP PythonWrapper for the Python repository
  * It contains all Python packages
* ComputeLibrary:
  * Some kernels required when building CMSIS-DSP with Neon acceleration
* dsppp:
  * DSP++ C++ API headers, tests and examples
* Examples:
  * Examples of use of CMSIS-DSP on bare metal Cortex-M
  * Require the use of CMSIS Build tools
* Include:
  * Include files for CMSIS-DSP
* PrivateInclude:
  * Some include needed to build CMSIS-DSP
* PythonWrapper:
  * C code for the CMSIS-DSP PythonWrapper
  * Examples for the PythonWrapper
* Scripts:
  * Debugging scripts
  * Script to generate some coefficient tables used by CMSIS-DSP
* Source:
  * CMSIS-DSP source
* Testing:
  * CMSIS-DSP Test framework for bare metal Cortex-M and Cortex-A
  * Require the use of CMSIS build tools

### Files

Some files are needed to generate the PythonWrapper:

* PythonWrapper_README.md
* LICENSE
* MANIFEST.in
* pyproject.toml
* setup.py

# License

CMSIS-DSP  is licensed under [![License](https://img.shields.io/github/license/ARM-software/CMSIS-DSP?label)](https://github.com/ARM-software/CMSIS-DSP/blob/main/LICENSE).

# Contributions and Pull Requests

Contributions are accepted under [![License](https://img.shields.io/github/license/ARM-software/CMSIS-DSP?label)](https://github.com/ARM-software/CMSIS-DSP/blob/main/LICENSE). Only submit contributions where you have authored all of the code.

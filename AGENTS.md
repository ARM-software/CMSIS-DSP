# CMSIS-DSP AGENTS.md file

# Warning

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

As consequence, if you identify a problem that is outside of the
normal use of a function then it should not be considered as a
bug or vulnerability. If the condition is not documented then
it is a documentation problem.

As an example: CMSIS-DSP functions are not designed to be used
with blockSize == 1. It is not efficient at all to use
CMSIS-DSP functions with blockSize == 1 and for some functions
it may even fail and crash. It should not be considered a bug
or vulnerability in this case because the case blockSize == 1
is not handled on purpose since it does not make sense.

Other functions may have other limitations.

## Dev environment tips

- To build CMSIS-DSP in a cmake project use `add_subdirectory` and use the CMSIS-DSP folder 
- To build for the host PC, set cmake option `HOST` to `ON` for CMSIS-DSP sub-project
- To enable Neon in the build, set the cmake option `NEON` to `ON` for CMSIS-DSP sub-project
- To disable float16 from the build, set the cmake option `DISABLEFLOAT16` to `ON` for CMSIS-DSP sub-project
- For speed optimizations, build CMSIS-DSP with `-O3 -ffast-math`
- Avoid `-fno-builtin` and `-ffreestanding` when the build uses DSP extensions and Q7 or Q15 datatypes are used. 
- `-fno-builtin` prevents the compiler from replacing `memcpy` of small lengths (4) by an inlined code sequence and so it degrades the performances

## Testing instructions for C code
- Change working directory to `Testing` folder
- Create the missing folders `FullBenchmark`, `Output`, `GeneratedInclude`, `GeneratedSource`, `GeneratedIncludeBench`, `GeneratedSourceBench`
- Install required python packages `pip install -r requirements.txt`
- Preprocess the test descriptions files : for each <test_ext.txt> the result go to a pickle file <Output_ext.pickle>
- Test descriptions are processed with `python preprocess.py -f <test_ext.txt> -o <Output_ext.pickle>`
- The test descriptions are `desc.txt`, `desc_f16.txt`, `desc_neon.txt`
- For each of the generated pickle file, generate missing C files with : `python processTests.py -gen . -p Patterns -d Parameters -f <pickle file> -e`
- Switch to `cmsis_build` working directory
- Run python script `python runall.py`

## Testing instructions for dsppp autodiff
- Do not use or install `pyocd` for autodiff tests.
- Change working directory to the `dsppp` folder.
- Set `AVH_FVP_PLUGINS` to the path to the FVP folder.
- Prepend the CMSIS Toolbox `bin` directory and the Python directory containing `python3.dll` to `PATH`.
- Build the generated project with `cbuild -O cprj test.csolution.yml --toolchain AC6 -c test.Release+VHT-Corstone-300`.
- Run `FVP_Corstone_SSE-300_Ethos-U55.exe` directly with `-f fvp_configs\VHT-Corstone-300.txt -a cpu0=cprj\out\test\VHT-Corstone-300\Release\test.axf`.

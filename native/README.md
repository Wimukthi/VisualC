# Native semantic service

The editor uses the stable libclang C API. service.c is compiled as a native C DLL for each IDE build. clang.def lists the imported entry points. Keep native/libclang.dll in this checkout. If it is absent, local completion remains available.

The bundled x64 native DLL was extracted from the [libclang 18.1.1 Windows distribution](https://pypi.org/project/libclang/18.1.1/). The downloaded wheel SHA-256 was verified as 4dd2d3b82fab35e2bf9ca717d7b63ac990a3519c7e312f19fa8e86dcc712f7fb. No Python interpreter, bindings or package manager are needed to run or compile VisualC. The clang-c headers are from [LLVM 18.1.1](https://github.com/llvm/llvm-project/tree/llvmorg-18.1.1/clang/include/clang-c). See [LICENSE.TXT](LICENSE.TXT) for the LLVM license and exceptions.

The build records the chosen compiler include paths in build/includes.txt. Rebuild after moving toolchains. The bundled compiler uses LLVM-MinGW for code generation and the separate libclang service for editor analysis.

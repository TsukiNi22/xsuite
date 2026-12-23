# Third party notices

xsuite is under the MIT license (see `LICENSE`). Its binaries also hold or use this code.

| Component | License | Use |
| --------- | ------- | --- |
| [libx](https://github.com/TsukiNi22/libx) | MIT | program and Android application shell |
| [libutils](https://github.com/TsukiNi22/libutils) | MIT | linked into the program |
| [JSON for Modern C++](https://github.com/nlohmann/json) | MIT | built into the program |
| [toml++](https://github.com/marzer/tomlplusplus) | MIT | built into the program |
| [OpenSSL](https://www.openssl.org) | Apache 2.0 | signatures and digests |
| [Qt 6](https://www.qt.io) | LGPL 3.0 | window (`--gui`) |

The Windows zip also holds unchanged DLLs from the MinGW packages of Fedora:

- Qt 6: LGPL 3.0, [sources](https://download.qt.io/official_releases/qt/).
- OpenSSL: Apache 2.0.
- GCC runtime: GPL 3.0 with the runtime library exception.
- winpthreads and the dependencies of Qt: each under its own license.

A DLL can be replaced by another build of the same library.

## JSON for Modern C++

Copyright (c) 2013-2025 Niels Lohmann

## toml++

Copyright (c) Mark Gillard

## MIT License (JSON for Modern C++, toml++)

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
documentation files (the "Software"), to deal in the Software without restriction, including without limitation the
rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit
persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the
Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

# Brainfuck Compiler
My attempt at making a Brainfuck compiler from first principles, with no prior compiler design experience

See [Cross-Compilation](#cross-compilation) below for all available system configuration

# Specifics and Extensions
This compiler expects _standard Brainfuck_, meaning everything defined by [the standard](https://brainfuck.org/brainfuck.html) applies. See `bfc --help` for some default settings and flag values for configuration of things like tape size

Aside from just being standard-compliant, this compiler has a few implementation-defined specifics:
1) _Tape wrapping_, meaning shifts beyond any end of the tape are _well-defined_ as _a wrap to the opposite end_, given no disabling extensions are in place
2) _Binary I/O_, meaning all writes of bytes like `0x0a` are guaranteed to be written strictly as `0x0a`, without modifications by the program itself
3) _No modification of the current cell on EOF_, meaning reading past end-of-file simply _doesn't change the current cell_ instead of overwriting it

A number of optional extensions is included, also found in `bfc --help`. Their effects are the following:
| `-fXXX` extension | Effect                                                                                                                                                                                                                                                                       |
| ----------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `hashtag`         | Enables a common `#` extension - a new command to print current state. Useful for debugging, prints the nearest 11 cells in ASCII, hexadecimal, unsigned decimal and signed decimal, as well as shows where the tape pointer currently points                                |
| `middle`          | Points the initial tape pointer to the middle of the allocated tape instead of the first cell. Can improve cache locality during frequent jumps behind the initial cell and eliminate frequent adjustments, plus give extra workspace if `no-tape-wrap` extension is enabled |
| `no-tape-wrap`    | Disables tape wrapping. Can drastically improve performance but accidentally leaving the tape boundaries makes the behavior _undefined_ again. `#` command from the respective extension still wraps during debug prints even with this extension on                         |

# Cross-Compilation
To make a cross-compiling compiler (e.g. compile Brainfuck code for arm64 macOS on a Linux amd64 machine) pass `-DBFC_TARGET_SYSTEM="<ISA>;<ABI>;<OS>"` to your CMake configuration command. Below is a table of all supported systems and the values to pass
<!-- |❌ Support not planned|🕐 Support planned|🚧 Work in progress|✅ Finished| -->
| OS    | ABI    | ISA   | Support             |
| ----- | ------ | ----- | ------------------- |
| Linux | sysV   | amd64 | 🚧 Work in progress |
| macOS | arm64e | arm64 | 🕐 Support planned  |

> [!IMPORTANT]
> All machines that are planning to run any compiler/cross-compiler are expected to have _8-bit bytes_ and use _two's complement_ to represent signed integers (which is implicitly asserted by the use of C++20+). C/C++ compiler of choice is **Clang**, _especially for Windows hosts_, since MSVC doesn't support some required C23 features as of right now

This way, in order to build a cross-compiler to amd64 Linux, you would pass `-DBFC_TARGET_SYSTEM="amd64;sysV;Linux"`

Not passing anything will use current system's configuration, if available

> [!TIP]
> You might need to add some missing platform-specific headers to your environment in case you're building a cross-compiler

# License
This project is distributed under the **Apache-2.0 License**.

See `LICENSE` for permissions, conditions and limitations.
# FileUnlock

FileUnlock is a lightweight, native Windows 11 utility for identifying which
processes are using or locking a file. The project is in its foundation phase.
The CLI currently shows help and version information. File-lock detection is
planned for a later phase.

## Requirements

- Windows 11 x64
- MSVC with C++23 support and the Windows 11 SDK
- CMake 3.25 or later (includes CTest) and Ninja
- Optional: VS Code with the recommended C/C++ and CMake Tools extensions

The project uses C++23 and the static MSVC runtime. Future system integration
will use the Win32 API. GitHub Actions builds and tests both presets.

## Build and test

Run these commands from the repository root in an x64 Native Tools Command
Prompt for Visual Studio.

```console
cmake --preset x64-debug
cmake --build --preset x64-debug
ctest --preset x64-debug

cmake --preset x64-release
cmake --build --preset x64-release
ctest --preset x64-release
```

The executable is `build/<preset>/fileunlock_cli.exe`. For VS Code, open the
folder with `code .` from the same prompt and select the matching CMake Tools
configure, build, and test presets.

## License

[MIT](LICENSE)

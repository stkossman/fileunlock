# FileUnlock

FileUnlock is a lightweight, native Windows 11 utility for identifying which
processes are using or locking a file. The core library can scan individual local
files through Windows Restart Manager. The CLI currently shows help and version
information.

`fileunlock::scan_file` accepts an absolute or relative `std::filesystem::path`,
including spaces and Unicode characters. It returns process identities (PID and
creation time) and application metadata, or a structured scan error with the
failed operation and a native error code when available.

Restart Manager reports processes using the registered file. Its results may
omit processes holding blocking file handles. An empty result gives no guarantee
that Windows will allow deletion or renaming. The scanner targets regular local
files. It rejects UNC paths, mapped network drives, device namespace paths,
alternate data streams, and files marked as reparse points. Long paths and paths
through reparse-point directories are outside the verified scope.

## Requirements

- Windows 11 x64
- MSVC with C++23 support and the Windows 11 SDK
- CMake 3.25 or later (includes CTest) and Ninja
- Optional: VS Code with the recommended C/C++ and CMake Tools extensions

The project uses C++23, the Win32 API, and the static MSVC runtime. GitHub Actions
builds and tests both presets.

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

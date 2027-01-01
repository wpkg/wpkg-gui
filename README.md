![WPKG Logo](https://wpkg.org/wpkg.png)

# WPKG Client and Service

## Build on Windows

Install CMake 3.21 or newer and either Visual Studio 2017 (v141) or Visual
Studio 2022 (v143). In the Visual Studio Installer, select **Desktop development
with C++**, the **C++ MFC for that toolset (x86 & x64)** component, and a Windows
SDK supported by that toolset. Use the Windows system copy of MSXML 6.0; it
ships with current Windows. No source edits, COM re-registration, or MSXML 3
substitution are needed. The compiler reads the type library from
`%SystemRoot%\System32\msxml6.dll` via `#import`, and the application creates
`DOMDocument60` at runtime.

From the repository root in PowerShell, run one of these configure commands,
then build and test using the matching directory:

```powershell
# VS 2022
cmake -S . -B build/vs2022-x64 -G 'Visual Studio 17 2022' -A x64
cmake --build build/vs2022-x64 --config Release
ctest --test-dir build/vs2022-x64 -C Release --output-on-failure --no-tests=error

# VS 2017
cmake -S . -B build/vs2017-x64 -G 'Visual Studio 15 2017' -A x64
cmake --build build/vs2017-x64 --config Release
ctest --test-dir build/vs2017-x64 -C Release --output-on-failure --no-tests=error
```

For 32-bit builds, use `-A Win32` and a separate build directory. Open the
`WPKG.sln` in the build directory to work in the IDE. `Debug` builds are also
available. The CMake projects use static MFC and the static MSVC runtime, with
narrow strings as in the original projects. The Windows SDK API macros are
not a guarantee that modern builds run on historical versions of Windows.

The fresh outputs are in `<build directory>/bin/Release/`:

| File | Purpose |
| --- | --- |
| `WPKGInst.exe` | WPKG Client settings GUI |
| `WPKGSrv.exe` | WPKG service |
| `WPKGMessage.exe` | Client status and logon message GUI |
| `wpkglogon.dll` | Legacy Winlogon notification DLL |

`wpkg_settings_test.exe` is the CTest executable, not a product. The `.vdproj`
MSI projects need the external Visual Studio Installer Projects tooling and
are not part of the CMake build. The checked-in `Sources/wpkg.sln` is the
legacy VS 2008 solution, not the CMake-generated one. The EXE and MSI files
under `Images/Setup` are historical and are not used by this build or CI.

## Tests and GUI smoke check

CTest checks the production settings importer, defaults, script variables,
command-line parsing, XML round trips including escaped text, and rejection of
malformed XML. Its default test uses synthetic XML and a temporary file; it
does not start the service or write registry or LSA settings. On a clean
Windows test machine, configure with `-DWPKG_TEST_UNCONFIGURED=ON` to also
check that a missing WPKG registry path does not resolve to a file.

To smoke-test the GUI, use an **interactive, disposable Windows VM with no
WPKG installation**, and an administrator PowerShell session (the GUI checks
its token at startup). Run the script against the executable just built:

```powershell
$exe = (Resolve-Path .\build\vs2022-x64\bin\Release\WPKGInst.exe).ProviderPath
$png = Join-Path $PWD 'wpkginst-smoke.png'
.\tests\smoke-gui.ps1 -Exe $exe -Screenshot $png
```

Use a new `.png` filename in an existing directory. The script starts the
settings GUI with a synthetic local `--settingsfile` in a temporary working
directory, captures the WPKG window, then closes it. It does not click Save,
install/start the service, run a deployment, or write WPKG settings. Success
means the script exits without error and produces a nonblank PNG of the WPKG
Client window. Do not substitute `--import`, `--export`, or `WPKGSrv.exe` in
this check.

## CI and lint

GitHub Actions runs on every push and pull request. The `windows-2022` matrix
uses VS 2022 with ATL/MFC for x64 and Win32. The
[Windows Server 2022 image](https://github.com/actions/runner-images/blob/main/images/windows/Windows2022-Readme.md)
and [Windows Server 2025 image](https://github.com/actions/runner-images/blob/main/images/windows/Windows2025-Readme.md)
both list the VS 2022 ATL/MFC component; the workflow checks for it explicitly
and uses the former. It runs CTest and the GUI smoke script, then uploads only
the per-architecture PNG for three days. VS 2017 is a separate local build,
not a toolchain installed by the workflow.

Run the linters and portable legacy-target regression test from the repo root:

```sh
go run github.com/rhysd/actionlint/cmd/actionlint@v1.7.7
sh tests/lint-cpp.sh
python3 -B -m unittest discover -s tests -v
```

`tests/lint-cpp.sh` checks the settings, command-line parser, XML adapter,
and C++ test sources with `cppcheck` for Win32 and x64. Set `CPPCHECK` to an
absolute path if the tool is not on `PATH`. This check, actionlint, and the
Python regression test do not replace the Windows build, COM integration test,
or GUI smoke check. MinGW is not an MFC build.

## Links

- [WPKG website](https://wpkg.org/)
- [WPKG documentation](https://wpkg.org/Documentation)
- [Original VS 2017 issue](https://github.com/wpkg/wpkg-gui/issues/1)

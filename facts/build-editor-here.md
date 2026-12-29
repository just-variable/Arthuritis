# Building the editor on this PC

**Confirmed 2026-12-27**
- Visual Studio 2022 builds the current source without changes to the project (Release, x86). Result: `Release/XXL-Editor.exe`.
- Libraries come from `Coding\vcpkg` (outside the project), triplet `x86-windows`: sdl2, fmt, nlohmann-json, inih, stb, libsquish, zlib.
- vcpkg is not registered with Visual Studio. The build passes it to MSBuild with `ForceImportBeforeCppTargets` = `vcpkg\scripts\buildsystems\msbuild\vcpkg.props`, `ForceImportAfterCppTargets` = `vcpkg.targets` in the same folder, `VcpkgEnabled=true` and `VcpkgTriplet=x86-windows`. To build by pressing the button in Visual Studio, `vcpkg integrate install` must be run once.
- The editor can open a project directly: `XXL-Editor.exe some.xecproj`.
- Editor code can be tested without its window: a small program linked with the object files in `XXL-Editor/Release` (all except `main.obj`) can load and save levels.

# Building the editor

**Confirmed**
- The project files need the **v143** toolset (Visual Studio 2022), a Windows 10 or 11 SDK and C++20. The README still says 2017/2019.
- Libraries come from vcpkg. The README lists inih, sdl2, stb, libsquish and nlohmann-json (`README.md:61-64`). The source also uses **fmt** and **zlib**, which the README omits.
- The published v0.5 program is 32-bit. The solution has x86 and x64 configurations.

**Plan:** Visual Studio Community 2022 with the "Desktop development with C++" workload, then vcpkg with the 32-bit libraries.

**Confirmed, 2026-12-27:** it builds, see [build-editor-here.md](build-editor-here.md).

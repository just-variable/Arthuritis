# Asserts are active in Release builds

- **Confirmed:** `XXL-Editor.vcxproj` contains no `PreprocessorDefinitions` or `NDEBUG` for any configuration.
- **Confirmed:** the published v0.5 program contains the text of the asserts, such as `lvlFile.tell() == nextObjOffset`. The checks are therefore active in it.
- A misread object stops the program instead of silently corrupting later data. A level that opens has passed every check that ran.

---
Basis: source at commit `d606cfc` and the published v0.5 program. Labels are explained in [README.md](README.md).

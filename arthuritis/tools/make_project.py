"""Writes Arthuritis.vcxproj from XXL-Editor.vcxproj, so that both programs always use the same settings and shared files.
Run it again when files are added to or removed from XXL-Editor.vcxproj. New files in arthuritis/app and arthuritis/parts need nothing.
"""
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
t = open(os.path.join(ROOT, "XXL-Editor.vcxproj"), encoding="utf-8-sig", newline="").read()


def sub(pattern, new, count):
    global t
    t, n = re.subn(pattern, new, t)
    assert n == count or count is None and n, (pattern, n)


sub(r"\{1DD045C4-CE0C-4058-9C28-A3E94EDC0C4B\}", "{6B0B7D52-54C6-4F0B-9E0A-3A1F6D2C9E77}", 1)
sub(r"<RootNamespace>XXLEditor</RootNamespace>", r"<RootNamespace>Arthuritis</RootNamespace>\n    <ProjectName>Arthuritis</ProjectName>", 1)
sub(r'<PropertyGroup Label="UserMacros" />', r'<PropertyGroup Label="UserMacros" />\n  <PropertyGroup>\n    <IntDir>$(ProjectDir)arthuritis\\build\\$(Configuration)\\</IntDir>\n  </PropertyGroup>', 1)
sub(r"(<AdditionalOptions>)", r"\1/DARTHURITIS ", None)
i = t.index("<ProjectReference ")
i = t.rindex("<ItemGroup>", 0, i)
t = t[:i] + '<ItemGroup>\n    <ClCompile Include="arthuritis\\app\\*.cpp" />\n    <ClCompile Include="arthuritis\\parts\\*.cpp" />\n  </ItemGroup>\n  ' + t[i:]
with open(os.path.join(ROOT, "Arthuritis.vcxproj"), "w", encoding="utf-8", newline="") as f:
    f.write(re.sub(r"\r?\n", "\r\n", t))
print("Arthuritis.vcxproj written")

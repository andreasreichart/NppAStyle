# NppAStyle

Source-code formatting inside [Notepad++](https://notepad-plus-plus.org/):
**C, C++, C++/CLI, Objective-C, C#, Java and JavaScript**, formatted by the
[Artistic Style](http://astyle.sourceforge.net/) (AStyle 3.6.29) engine -
whole files or selected lines, one undo step per run, your caret preserved.

## License and Provenance

Maintained **fork** (since December 2026) of the dormant
[ywx/NppAStyle](https://github.com/ywx/NppAStyle): fork releases are based on
upstream 0.2.9, every change is tracked in [`CHANGELOG.md`](CHANGELOG.md), and
it ships vendored AStyle 3.6.29 adapted to Notepad++ 8.x.

Bugs: <https://github.com/andreasreichart/NppAStyle/issues>

The plugin is **GNU GPL v3** ([`LICENSE`](LICENSE)); the bundled Artistic Style
library is MIT; vendored Notepad++/Scintilla headers carry their own licenses -
see [`NOTICE`](NOTICE), [`AUTHORS`](AUTHORS), [`licenses/`](licenses/).

## Installation

1. Download the zip matching your Notepad++ architecture from the
   [releases](https://github.com/andreasreichart/NppAStyle/releases):
   `NppAStyle-<version>-x64.zip` (64-bit), `-Win32.zip` (32-bit) or
   `-ARM64.zip` (ARM64 Notepad++).
2. Unzip, then copy `NppAStyle.dll` into `<Notepad++ install>\plugins\NppAStyle\`
   - or use **Settings => Import => Import plugin(s)...**
3. Restart Notepad++; the **NppAStyle** submenu appears under *Plugins*.

The plugin DLL must match your Notepad++ architecture - Notepad++ silently
ignores a mismatched one (e.g. a 32-bit DLL in a 64-bit install).
Build it yourself instead? `msbuild NppAStyle.sln /p:Configuration=UnicodeRelease
/p:Platform=x64` (VS 2026, toolset `v145`) - output `build\x64\NppAStyle.dll`.

## Using NppAStyle

| Command | Description |
| --- | --- |
| **Format Code** (`Alt+Z`) | Formats the whole document - pure AStyle, the supported mode; caret and selection preserved. |
| **Format Selection** | Formats only the lines touched by the selection - see [Limitations](#limitations-of-format-selection). |
| **Undo Last Formatting** | Undoes the last action without moving your caret (Notepad++'s own Undo jumps into the change). |
| **Options ...** | Full AStyle option set per language, with live preview. |
| **ReadMe ...** / **About ...** | End-user documentation inside the editor. |

**Configure each language first.** 
- The six languages each have an independent option set (one section of
  `%APPDATA%\Notepad++\plugins\config\NppAStyle.ini`): 
  in the Options dialog pick the *Language*, choose at least a 
  **Brace Style**, *Save* (stores all six; *Cancel* discards). 
- An unconfigured language has no brace style - Format Code then shows a hint 
  pointing at the Options dialog instead of guessing one. The set for the 
  document's language is selected automatically.

### Limitations of Format Selection

Artistic Style **cannot format file regions** - it needs the surrounding
context for indentation - so this command works by approximation:

- Selections are extended to **whole lines**.
- The nesting level before the selection is recovered by a simple brace scan;
  `#if`/`#endif` blocks with unpaired braces, boundaries splitting a comment,
  string or statement, or unbalanced braces earlier in the file can leave the
  result **one indent level off**. Code is never damaged - one **Undo** restores
  it; an unparseable fragment is refused with a warning.
- File-global options (e.g. *Newline at end of file*) do not apply to fragments.

Use it for small, self-contained regions; when in doubt, format the whole file.

The same notes ship as plain text in [`readme.txt`](readme.txt)
(the in-app **NppAStyle => ReadMe ...** text); both files are kept in sync.

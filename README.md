# NppAStyle

Artistic Style plugin for [Notepad++](https://notepad-plus-plus.org/) - formats
**C, C++, C++/CLI, Objective-C, C#, Java and JavaScript** source code with the
[Artistic Style](http://astyle.sourceforge.net/) (AStyle 3.6.29) engine.

It loads as a native DLL into Notepad++ and adds an **NppAStyle** submenu:

| Command | Description |
| --- | --- |
| **Format Code** (`Alt+Z`) | Formats the whole document. Pure AStyle - the supported, well-tested mode. |
| **Format Selection** | Formats only the lines touched by the selection. See [Limitations](#limitations-of-format-selection). |
| **Options ...** | Full AStyle option set per language, with a live preview. |
| **ReadMe ...** / **About ...** | Documentation and provenance inside the editor. |

Each of the six languages has its own independent option set, stored in its own
section of `%APPDATA%\Notepad++\plugins\config\NppAStyle.ini`. In the Options
dialog, *Save* stores all six languages; *Cancel* discards every change.

## Installation

1. Download `NppAStyle.zip` from the [releases](https://github.com/andreasreichart/NppAStyle/releases).
2. Copy `NppAStyle.dll` into `<Notepad++ install>\plugins\NppAStyle\`, or use
   Notepad++ **Settings => Import => Import plugin(s)...** and restart Notepad++.

**The bitness must match:** 64-bit Notepad++ silently ignores 32-bit plugin
DLLs. Modern Notepad++ installs are x64, so use the x64 build.

## Building

```
msbuild NppAStyle.sln /p:Configuration=UnicodeRelease /p:Platform=x64
```

Requires Visual Studio 2026 (MSVC toolset `v145`, set in both project files).
Output: `build\x64\NppAStyle.dll`. Only the DLL
needs to be deployed. Architecture and data flow are described in
[`AGENTS.md`](AGENTS.md).

## Limitations of Format Selection

Artistic Style has **no way to format a region of a file**: it always formats a
complete source unit, and it needs the surrounding context (which class,
namespace or function you are inside) to get the indentation right.
*Format Selection* therefore works by approximation, not by AStyle support:

- The selection is always extended to **whole lines**; a partially selected
  line is formatted completely.
- The formatter is fed artificial wrapper blocks that reproduce how deeply
  nested the selected lines are, and those wrappers are stripped from the
  result again. The nesting level is counted by a simple brace scan, so
  unusual code **before** the selection can shift the base indentation:
  - preprocessor conditionals (`#if` / `#ifdef` / `#endif`) whose braces do not
    pair up inside the selection,
  - selection boundaries that split a comment, a string literal or a statement,
  - unbalanced braces earlier in the file.

  In those cases the result can come out **one indent level off**. Your code is
  never damaged, and a single **Undo** restores it.
- Options that affect the file as a whole have no effect on a fragment, notably
  *Newline at end of file*.
- If the formatter cannot make sense of the selected fragment, the selection is
  left unchanged on purpose and a warning is shown.

**Recommendation:** use Format Selection for small, self-contained regions - the
body of a function, a single class, one statement block. When in doubt, format
the whole file with *Format Code*.

## Project provenance

This is a maintained **fork** (since December 2026) of the original, dormant
[NppAStyle](https://github.com/ywx/NppAStyle) plugin by YWX. Fork release
**1.0.0** is based on upstream 0.2.9 and tracks all changes in
[`CHANGELOG.md`](CHANGELOG.md). The vendored AStyle library was updated to
3.6.29 and the plugin was adapted to Notepad++ 8.x.

Bug reports: <https://github.com/andreasreichart/NppAStyle/issues>

## License

The plugin is licensed under the **GNU General Public License v3**
([`LICENSE`](LICENSE)). The bundled Artistic Style library is MIT; the vendored
Notepad++ and Scintilla headers carry their own licenses - see
[`NOTICE`](NOTICE), [`AUTHORS`](AUTHORS) and [`licenses/`](licenses/).

End-user documentation also ships as plain text in [`readme.txt`](readme.txt),
which is the text shown by **NppAStyle => ReadMe ...**; the limitation notes are
kept in sync between that file and this README.

# Changelog

All notable changes to this project are documented in this file.
The format follows [Keep a Changelog](https://keepachangelog.com/), and this
project adheres to semantic versioning.

Upstream project: https://github.com/ywx/NppAStyle (dormant since Dec 2023).
Entries from 0.2.0 to 0.2.9 are the upstream history; everything under
*Unreleased* is contributed by this fork.

## [1.0.0] - 2026-12-12 (fork release)

### Added
- Continuous integration: GitHub Actions workflow (`.github/workflows/build.yml`)
  builds `UnicodeRelease|Win32` and `UnicodeRelease|x64` on every push/PR, uploads
  the DLL (and PDB) as build artifacts, and drafts a release with a zip containing
  the x64 `NppAStyle.dll` plus LICENSE/NOTICE/readme.txt when a `v*` tag is pushed.
  The compiler toolset is now an MSBuild property (`ToolsetOverride`, default
  `v145`), so VS 2022 (v143) can build the project again.
- First batch of new AStyle 3.6 options exposed in the Options dialog
  (Formatting Options set): **Newline at end of file** (`eof-newline`),
  **Squeeze whitespace** (`squeeze-ws`), **Maximum Empty Lines**
  (`squeeze-lines`), and **Max Code Length Mode** (`max-code-length-mode`
  = code / total / ignore-side-comments, incl. the experimental
  ignore-side-comments mode). The options dialog was relaid out (440x360
  DLU): the Preview group and its Scintilla view grew by ~47 DLU, the
  "Tab Settings" frame moved down next to the button row.
- License and attribution files: `LICENSE` (GPL v3), `licenses/AStyle-License.md`
  (MIT), `licenses/Scintilla-License.txt`, `NOTICE`, `AUTHORS`.
- `CHANGELOG.md` (this file), serving as the GPL v3 §5 notice of modification.
- `AGENTS.md` developer/architecture guide.
- Fork release versioning (`1.0.0`, upstream base tracked separately as `0.2.9`)
  and a redesigned About dialog showing fork provenance, AStyle commit,
  third-party attributions and the GPL warranty notice.
- Per-file modification notices and fork copyright in all plugin sources
  meaningfully changed by this fork.

### Changed
- About dialog redesigned: the 26-control `IDD_ABOUT_DLG` template was replaced
  by a read-only Scintilla text view (like the ReadMe dialog); the dynamic
  header is built at runtime from the `NppAStyleVersion.h` macros and the prose
  lives in `NppAStyle/about.txt` (a `READMEDATA` resource). Version strings in
  the About UI now always match the header without any `.rc` editing.
- Vendored Artistic Style library updated **3.4 → 3.6.29** (final upstream
  release; includes JS-mode formatter fixes and new options; upstream
  relicensed AStyle from GPL v3 to MIT).
- Plugin adapted to the 3.6 API: `ASStreamIterator::getOutputEOL()` was
  renamed upstream to `getLastOutputEOL()` (`AStyleCode()`).
- Build migrated to Visual Studio 2026 / MSVC toolset **v145**.
- Both projects now compile with **C++20** (`/std:c++20`, `/std:c17`),
  required by AStyle 3.6 (`std::string_view`, `std::optional`).
- Adaptions for Notepad++ 8.x: vendored headers (`PluginInterface.h`,
  `Notepad_plus_msgs.h`, `menuCmdID.h`) updated to current N++ releases;
  exported plugin interface switched from `TCHAR` to `wchar_t`;
  `afxres.h` replaced with `winres.h` (no MFC dependency).
- Build outputs consolidated: `OutDir`/`IntDir` of both projects route all
  artifacts to `build\` (previously `bin\` and `AStyleLib\Release\`).
- `.gitignore`: `bin/` re-enabled as an ignore rule.
- About/version strings now report "Artistic Style 3.6"
  (`NppAStyleVersion.h`, `readme.txt`).
- Option persistence refactored: `NppAStyleOption.cpp` now declares every
  persisted option once in descriptor tables (INI key, member pointer,
  default, valid range and fallback); `reset()`, `loadConfigInfo()` and
  `saveConfigInfo()` are table-driven, replacing ~60 hand-synced
  `Get`/`WritePrivateProfileString` calls. New options are one table row.
  INI keys and sections are unchanged, so existing `NppAStyle.ini` files
  remain compatible.

### Fixed
- `maxCodeLength` type confusion (AGENTS.md issue #2): the member is now a
  plain `int` (0 = "do not change", 50..200 otherwise) instead of a `size_t`
  holding `std::string::npos`; the old code wrote a narrowing `-1` into the
  INI via `_itot()` and only round-tripped by accidental clamping. Legacy
  INI values are clamped to 0.
- Options dialog: the `IDC_CBB_MaxContinuationIndent` handler was missing a
  `break` and fell through into the `IDC_CBB_MaxCodeLength` case, so
  changing the max-continuation-indent combo also silently overwrote the
  max-code-length setting with an unrelated value.
- The `---` separator in the plugin menu is now explicitly registered as a
  separator. `setCommand()` used to reject its `NULL` function pointer; the menu
  looked right only because the zeroed entry coincidentally carried a `NULL`
  `_pFunc` (which is Notepad++'s `MF_SEPARATOR` marker). `setCommand()` now
  accepts `NULL` only for the `"---"` entry.
- The "unsupported language" message now correctly lists JavaScript among
  the supported languages.
- With brace style "None", *Format Code* no longer does nothing silently —
  it shows a hint to select a Brace Style in *Options ...* first.
- `formatCode()` checks the `malloc` result before using the text buffer.
- All message boxes are now owned by the Notepad++ main window (they used
  to be unowned, e.g. appearing behind Notepad++ on multi-monitor setups).
- Fixed x64 narrowing conversions of Scintilla message results (compiler
  warnings C4244): document length, caret position and line numbers are now
  held in Scintilla's pointer-sized `sptr_t` instead of `int`/`long`/
  `unsigned int`, removing silent truncation on 64-bit builds.

## [0.2.9] - 2023-12-20 (upstream)

### Fixed
- Bug fix release (see upstream commit "fix a bug").

## [0.2.8] - 2022-07-05 (upstream)

### Added
- Six independent option sets — one per language (C, C++, Java, C#,
  Objective-C, JavaScript); `formatCode()` auto-selects by document language,
  each language with its own INI section.

### Changed
- Artistic Style library updated to 3.4.

## [0.2.3] - 2016-12-25 (upstream)

### Changed
- Artistic Style library updated to 2.06.

## [0.2.2] - 2016-12-19 (upstream)

### Added
- x64 build support.

### Changed
- Options dialog usability improvements.

## [0.2.1] - 2015-12-31 (upstream)

- Maintenance release.

## [0.2.0] - 2015-10-06 (upstream)

- Initial public releases of the Artistic Style plugin for Notepad++.

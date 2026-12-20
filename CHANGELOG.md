# Changelog

All notable changes to this project are documented in this file.
The format follows [Keep a Changelog](https://keepachangelog.com/), and this
project adheres to semantic versioning.

Upstream project: https://github.com/ywx/NppAStyle (dormant since Dec 2023).
Entries from 0.2.0 to 0.2.9 are the upstream history; entries from **1.0.0**
on are contributed by this fork.

## [1.1.2] - 2026-12-21 (fork release)

### Fixed
- `NppAStyle.rc`: the binary `FILEVERSION`/`PRODUCTVERSION` directives
  still read `1,1,0,0` in the v1.1.1 release - only the `FileVersion`/
  `ProductVersion` string values had been bumped. All three release DLLs
  therefore reported binary file version 1.1.0.0, which the Notepad++
  plugin list validator (it reads the binary version resource, not the
  strings) rejected. Both directives now read `1,1,2,0` and match the
  string values.
- CI: the tag-time *Check version consistency* step now also verifies
  the binary `FILEVERSION`/`PRODUCTVERSION` directives in `NppAStyle.rc`
  against the tag, not just the string values - a release can no longer
  ship a DLL whose binary version disagrees with its tag.

## [1.1.1] - 2026-12-20 (fork release)

### Added
- **ARM64 build**: `UnicodeRelease|ARM64` configuration for both projects
  (AStyleLib and the plugin DLL) plus the solution mapping; CI builds it as a
  third matrix entry and the release drafts an `NppAStyle-<tag>-ARM64.zip`
  next to the x64 and Win32 ones. The shared `pe-bitness` action now knows
  `IMAGE_FILE_MACHINE_ARM64` (0xAA64) and verifies the ARM64 DLL in the build
  and release jobs. The plugin binary is functionally identical - ARM64
  Notepad++ installs simply get a matching DLL instead of a silently ignored
  one. Contributed by Christian Grasser (PR #1).
- `.github/dependabot.yml`: monthly version updates for the GitHub Actions
  used by the CI workflow. Contributed by Christian Grasser (PR #1).

### Changed
- CI action versions: `actions/checkout`, `actions/upload-artifact` and
  `actions/download-artifact` to v7, `softprops/action-gh-release` to v3
  (Node 24 runtime; no behavior change for this workflow).
- Release notes: install hint now also covers the ARM64 zip.

## [1.1.0] - 2026-12-13 (fork release)

### Added
- **Format Selection** menu command: formats only the
  lines touched by the selection instead of the whole document. The
  selection is snapped to whole lines; the brace nesting depth before the
  selection is re-created with synthetic scope blocks so the fragment keeps
  its surrounding indentation, and the formatted fragment is spliced back
  into the document as a single undo action, keeping the result selected.
  AStyle's checksum safety (`getChecksumDiff()`) guards the splice: if the
  formatter did not understand the fragment, the document is left untouched
  and a message box explains why (no silent no-op); the ReadMe dialog text
  points to the limitations section.
  `fpRunProc` gained a `void *ctx` parameter for the splice range.
  Known limitations (Artistic Style has no region/partial-file support, so
  this is an approximation - documented for users in `readme.txt`, section
  "Limitations of Format Selection"): selection is snapped to whole lines;
  the base indent comes from a simple brace scan of the preceding text, so
  `#if`/`#endif` blocks that do not pair up inside the selection, boundaries
  splitting a comment/string/statement, or unbalanced braces earlier in the
  file can leave the result one indent level off; file-wide options such as
  `eof-newline` have no effect on a fragment.
- CI: version consistency check on tag pushes - the tag,
  `NPPASTYLE_CONTR_RELEASE_STRING` (`NppAStyleVersion.h`) and the
  `FileVersion`/`ProductVersion` literals of `NppAStyle.rc` must match, so a
  release cannot ship a DLL whose file properties disagree with its tag.
  Release notes are now generated from the matching
  `CHANGELOG.md` section plus the install/bitness hint.
- `README.md` (project front page): feature overview, installation, build
  instructions and the Format Selection limitations.
- User-facing limitation notes for Format Selection in `readme.txt`
  (section "Limitations of Format Selection", which is also the in-app
  *ReadMe ...* text) and in the *About ...* text `NppAStyle/about.txt`.
- Usage documentation: `readme.txt` ("How to Use NppAStyle"), `README.md`
  and the *About ...* text now explain that every language has its own
  option set and needs a Brace Style from the Options dialog before it
  can be formatted - an unconfigured language shows the "No Brace Style
  is selected" hint instead of the plugin guessing a style.
- `tests/algorithm/test_format_position_map.py`: executable model
  specification for the caret/selection rank mapping of *Format Code*
  (hand-computed cases plus a fuzz over whitespace-only rewrites; exit
  code 0 = all pass). Developer-only - not compiled, not shipped.
- **Undo Last Formatting** menu command: undoes the most recent action
  (a formatting run is always exactly one undo step) and leaves the caret
  where it was instead of jumping into the change the way Notepad++'s own
  Undo does. If the caret sat inside the restored text, the restored
  region is shown as a selection. Ctrl+Z deliberately stays untouched -
  Notepad++ handles that accelerator before any plugin can.

### Changed
- Menu order: the *Undo Last Formatting* command sits directly below the
  two editor commands (*Format Code*, *Format Selection*) - above the
  separator that precedes the dialog/documentation entries.
- Options dialog: switching the *Language* combo also refreshes the
  live preview (previously it kept showing the previous language).
- `README.md` restructured for its role as the GitHub front page - short
  teaser, license/fork provenance first, then manual installation and
  operation - and its prose packed by about a quarter without losing the
  limitation notes that are kept in sync with `readme.txt`.
- Options dialog **Import**/**Export** now cover all six language sections
  instead of only the currently selected one; import resets to the
  defaults first, so the selected file fully defines the configuration,
  and pressing **Cancel** afterwards still reverts the import.
- `NppAStyleOptionSet::loadConfigInfo()` now restores the
  `languageAStyleOption[i].languageMode == i` invariant after loading
  (`NppAStyleOption::reset()` clears that non-persisted member).
- CI: the push trigger listed `main`, a branch this repository does not have -
  pushes to `master` built nothing. It now builds `master` and `devel`, and a
  tag build is no longer cancelled by a concurrent push.
- CI: release drafts now ship **one zip per bitness** (x64 and Win32) instead
  of an x64-only zip; each zip carries its DLL as `NppAStyle.dll` (the plugin
  name comes from the exported `getName()`, the file name is free) and a PE
  header check fails the release if a staged DLL's machine type does not
  match its zip. Both archives additionally carry `AUTHORS`, `README.md` and
  `CHANGELOG.md` (the latter is the GPL v3 modification notice and belongs
  in a release).
- Doxygen style documentation for new and heavy-touched code.
- Options dialog: the INI file is re-read when *Options ...* opens, so
  configuration edited externally (or saved by a second Notepad++ instance)
  appears in the dialog instead of the stale startup copy; *Cancel* still
  reverts to that re-read state and never writes to the INI.
- *Use Same Settings As Current Notepad++ View*: the option now maps the
  Notepad++ "Insert tabs"/"Insert spaces" setting correctly to AStyle
  `indent=tab` (tabs for indentation, spaces for alignment) respectively
  `indent=spaces`, and the tab width is read for both modes (previously the
  width was only applied consistently for the tab mode).

### Fixed
- CI release pipeline: the *Check DLL bitness* step was itself buggy and
  failed the tag release - it seeked past the PE `Machine` field (reading
  the time stamp instead of the machine type) and the helper function
  polluted its own return value with log output. Replaced by the shared
  composite action `.github/actions/pe-bitness`, now run **twice**: in the
  build job on the freshly staged DLL (before upload) and in the release
  job on the downloaded artifact; parse failures hex-dump the file head.
- *Format Code* (Alt+Z) no longer destroys the caret position, the
  selection, or the undo granularity: the whole-document replace is now
  one `SCI_BEGINUNDOACTION`/`SCI_ENDUNDOACTION` group (a single Ctrl+Z
  undoes the formatting without swallowing unrelated typing), and caret
  and selection ends are relocated into the formatted text. Relocation
  uses the non-whitespace character **rank** (AStyle's checksum property
  guarantees the non-ws stream is unchanged), so carets survive line
  inserts/removals, re-indentation and brace-style line splitting; a
  caret sitting inside a whitespace gap keeps its relative spot in the
  gap. The previous code restored only the caret's line number.
- Options dialog: editing several languages in one session lost work
  (data loss). Switching the *Language* combo copied the freshly selected
  language over `m_astyleOption` without ever writing the previous
  language's edits back into `NppAStyleOptionSet`, so **Save** persisted
  only the last-viewed language. The dialog now commits the displayed
  language whenever it is switched away from (and on Save), so all six
  languages are saved. A snapshot taken when the dialog opens is restored
  by **Cancel** and by the window close button (`WM_CLOSE` was previously
  unhandled, which destroyed the dialog window and left `isCreated()`
  stale), so discarding edits works for every language and the INI file
  stays untouched.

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
- `maxCodeLength` type confusion: the member is now a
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

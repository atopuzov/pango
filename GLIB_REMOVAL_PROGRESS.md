# GLib removal progress

## Tool versions (Phase 0)
meson 1.12.1, ninja 1.13.2, Apple clang 21.0.0, glib 2.90.2, harfbuzz 15.2.0,
cairo 1.18.6, fontconfig 2.18.4, freetype 26.7.20, pixman 0.46.4, libpng 1.6.59.

## Baseline (unmodified code, before Phase 0.3)
- Config A (`_build`): builds. 78 "warning:" lines (most are linker
  version warnings). Tests: 21 OK, 0 fail, 4 skip.
- Config B (`_build-ct`): builds. 40 "warning:" lines. Tests: 18 OK, 0 fail, 4 skip.
- Skipped in both configs: cxx-test, test-shape, test-font-data, test-itemize.

## After Phase 0.3 (layout tests enabled on darwin)
- Config A: 24 OK, 1 fail, 4 skip.
- New passing tests: test-layout, test-layout2, test-no-fonts.
- Baseline-failing: test-fonts (/fontsets/cantarell, /fontsets/mono,
  /fontsets/mono2). Cause (checked): fontconfig 2.18.4 gives a different
  font order and adds `@wght=400` to some descriptions, so the output
  differs from the golden files. Changing `FONTCONFIG_FILE` to the Homebrew
  path does not fix it (the test loads its own fonts.conf), so the path
  was NOT changed. The golden files must not be regenerated without your
  approval.

## Warning baseline (compiler warnings only, no linker warnings)
Linker warnings (`built for newer version 27.2`) grow with each new
executable, so count only the compiler warnings. After Phase 1.1:
config A 14, config B 13 (see commit log for later changes).
The options `xft`, `introspection`, `documentation` and `sysprof` no longer exist.
Do not pass them. Set up the build directories like this:

    meson setup _build    -Dfontconfig=enabled  -Dfreetype=enabled  -Dcairo=enabled -Dlibthai=disabled -Dbuild-examples=false -Dbuild-testsuite=true
    meson setup _build-ct -Dfontconfig=disabled -Dfreetype=disabled -Dcairo=enabled -Dlibthai=disabled -Dbuild-examples=false -Dbuild-testsuite=true

## Third configuration (Phase 5.3)
    meson setup _build-nothreads -Dthreads=none -Dfontconfig=enabled -Dfreetype=enabled -Dcairo=enabled -Dlibthai=disabled -Dbuild-examples=false -Dbuild-testsuite=true

## Steps
- Phase 0.1 — done
- Phase 0.2 — done
- Phase 0.3 — done (test-fonts is a known failure) — 5b2450aa

- Phase 0.4 — done (golden renders: `tests/golden/{fc,coretext}`, 23 PNGs each;
  tests `golden-render-fc` and `golden-render-coretext`; config B runs only
  the coretext test; PNGs made from unmodified library code)
- Phase 0.5 — done
- Phase 1.1 — done (Xft removed)
- Phase 1.2 — done (engine and module API removed)
- Phase 1.3 — done (pango-ot removed)
- Phase 1.4 — done (introspection, gi-docgen build and wraps removed; the docs markdown stays, the man page build stays)
- Phase 1.5 — done (sysprof removed; pango_trace_mark is a no-op macro)
- Phase 1.6 — done (serializer kept, no change)
- Phase 2.1 — done (tools/gen-unicode-tables.py, pango/pango-unicode-tables.h)
- Phase 2.2 — done (pango-unicode.[ch])
- Phase 2.3 — done (tests/test-unicode-equiv.c passes for all code points)
- Phase 2.4 — done (all call sites in pango/ use pb_unichar_*; g_unichar_to_utf8 stays for Phase 3)
- Phase 3.1 — done (pango-base-private.h, pango-base.c, pango-log.h, tests/test-base.c)
- Phase 3.2 — done. The only g_/G_ names left in pango/*.c are GObject, GType, GListModel, GMarkup, GBytes, threads (GMutex, GPrivate, GAsyncQueue, atomics), GIO error names and win32 helpers
- Phase 8 — done (public headers use C types; PangoSList, PangoList, PangoError are real structs)
- Phase 10.5 — Linux check in a container (colima, Debian sid, arm64, GCC 15 and clang 23,
  fontconfig + FreeType, HarfBuzz 11 or newer from the distribution). Config A and
  `-Dthreads=none` build with tests, tools and examples. 27 tests pass, 2 fail
  (`test-font`, `test-font-data`) and 6 skip. The original code on `main` fails the same two
  tests in the same container, so they are baseline (font metrics of the distribution fonts).
  `objdump -p` shows no GLib in the NEEDED entries of the three libraries and the three
  tools (`ldd` shows `libglib` only through the HarfBuzz of Debian). With a pkg-config
  directory without GLib (and `harfbuzz.pc` without `glib-2.0`), both configs build, with
  no `glib` in the compile commands, and give the same results. The build found one error
  (a second declaration of `program_invocation_short_name`), now fixed. A build with
  clang, AddressSanitizer and UBSan runs the tests without memory errors. The leaks (all
  from font maps that stay alive at exit) are the same as on `main`. Known: clang
  `-fsanitize=function` reports many calls through callbacks with other pointer types
  (for example a hash function for `const void *` that takes a typed pointer). They are
  correct on all supported ABIs, but formally undefined. They are not changed.
- Phase 10.4 — Windows compile check with mingw-w64 (x86_64 and i686, GCC 16.2). The cross
  files are `build-aux/cross/mingw-w64-{x86_64,i686}.ini`. The build compiles and links
  libpango, libpangowin32 (with the DirectWrite file), libpangocairo, pango-view, pango-list,
  pango-segmentation, all tests and the cairo examples against Cairo, HarfBuzz and FriBidi
  from the wraps. The imports of the Pango DLLs and tools have no GLib DLL. The build
  found and fixed these errors: the `pb_*` functions were not exported from the DLL;
  `PB_LIKELY` had no outer parentheses; `locale.h` and `windows.h` were missing;
  `bool` was passed for `BOOL` in the DirectWrite file; the hash callback of the font cache
  had the wrong type; `setenv`, `WIFEXITED` and the shell quoting in the test harness are
  not on Windows; the cpp flags (thread define) were missing for the DirectWrite file.
  The atomic operations use `pb_atomic_*` only (no `stdatomic.h`), for MSVC.
  Nothing was run: there is no Windows or Wine here.
- Phase 13 — done (see "Final acceptance" below).
- Phase 12 — done. `utils/viewer-util.[ch]` has a small option parser (a replacement for
  GOption), a helper to start `gm` with a pipe, and a file reader. pango-view, pango-list
  and pango-segmentation use them and are built again (`subdir('utils')`). The Cocoa icon
  is a C array that `utils/embed-file.py` makes. The cairo examples use plain C and are
  built in config A (`-Dbuild-examples=true`). `pangowin32tobmp.c` is ported but not built.
  The tools run: `pango-list`, `pango-segmentation --kind=word --text=...` and
  `pango-view --no-display -o file.png --text=...` give correct output.
- Phase 11 — done for tests/ and tools/ (every test program uses `tests/pango-test.[ch]`
  and the `pb_*` base layer; no target in tests/ and tools/ uses GLib; the GLib deps are
  deleted from meson.build). Details: the harness writes TAP (`-k`, `--tap`, `-p`).
  The GLib script names are in `tests/script-nicks.h` (made from GLib 2.90).
  `test-unicode-equiv` is replaced by `test-unicode`, which checks a hash of all Unicode
  properties; the hash was checked against GLib 2.90 in a separate program.
  The markup parser test checks a hash of the events of each input (hashes from
  GMarkupParseContext). `test-base` uses fixed values. Directory listings are sorted.
  `testlanguage` starts itself as a child process. `test-pangocairo-threads` waits on an
  async queue. All three configurations pass all tests except the baseline `test-fonts`.
- Phase 10 — partly done. 10.1: the CoreText backend builds for all Apple systems
  (`host_system == 'darwin'`) and `build-aux/cross/ios-arm64.ini` exists. The
  cross build configures. The libpango sources compile for iOS arm64 (36 objects). It
  stops in pangocairo because pkg-config gives the macOS Cairo and not a Cairo for iOS. The
  iOS libraries are not linked: use the wraps in subprojects/ (for example
  `--force-fallback-for=cairo,pixman,harfbuzz,fribidi`) on a host that can do it.
  10.2 and 10.3: cross files for emscripten and Android, and `build-aux/android/fonts.conf`
  (not tested). 10.4 (Windows review) and 10.5 (Linux grep) are not done.
- Phase 9 — done (no glib_dep in the library; GLib-free check of section 2.5 passes for the three libraries; see the note about HarfBuzz below)
- Phase 7 — done (PangoObject runtime in pango-object.[ch]; all types converted; enum tables generated by tools/gen-enum-tables.py; no library links GObject. The viewer and tools in utils/ are not built until Phase 12)
- Phase 6 — done (no GListModel; gio-2.0 is not a dependency of the library; only the cocoa viewer of utils/ still needs it, until Phase 12)
- Phase 5 — done (pango-base-thread.c; the library uses pb_* threads; `-Dthreads=none` builds and passes all tests except test-fonts. test-pangocairo-threads is skipped in that config)
- Phase 4 — done (pango-markup-parser.c replaces GMarkup; PangoMarkupParser is public and opaque)

## Known issues / deviations
- The GLib-free check with a pkg-config directory that has only the allowed `.pc` files
  cannot be done here: the Homebrew `harfbuzz.pc` requires `glib-2.0`. The check with
  `otool -L`, `nm -u` and `grep` on the three libraries passes. Do the pkg-config check on
  a host that has a HarfBuzz without GLib.
- Phase 12 is not done. utils/ is not built (`subdir('utils')` is a comment in meson.build).
- Branch names: `glib-removal/<topic>` is not possible in git, because the branch
  `glib-removal` exists. Phase 7 used the sub-branch `glib-removal-phase7`
  and was fast-forwarded into `glib-removal`.
- Object system (Phase 7): private data of a type is not at a fixed offset of the
  struct. All private data follows the instance of the leaf type, and the class has
  the offset of each depth. Interface entries name a `get_type` function, not a
  constant type. Class private structs of PangoFont and PangoFontMap are members at the
  end of the public class structs. Properties are deleted.
- The public log API is in `pango/pango-log.h`, the error domains and codes in
  `pango/pango-error.h`, and the object system in `pango/pango-object.h`.
- The public log API is in a new header, `pango/pango-log.h`, not in
  `pango-object.h` (that header does not exist yet).
- The pb hash table visits entries in the order of insertion. GLib's order
  depends on the hash function.
- Until Phase 8, `PangoSList`, `PangoList` and `PangoError` are typedefs of the
  GLib types, and `pb_*error*` call GLib. `pango-base-private.h` includes
  `<glib.h>` for this reason. Phase 8 removes both.
- The `pb_*` functions are exported from libpango with default visibility.
  The plan says hidden, but libpangoft2 and libpangocairo are separate
  libraries and must call them. No installed header declares them.
- Unicode tables (Phase 2) use Unicode 17.0.0, the version of GLib 2.90.
  HarfBuzz 15.2 has newer data, so type, script and mirror tables are
  generated (tools/gen-unicode-tables.py). Decomposition still uses HarfBuzz.
- GLib 2.90 gives line break class XX for U+33500..U+3FFFD (reserved). The
  Unicode data gives ID. We follow the Unicode data. test-unicode
  keeps the hash of the Unicode data with ID in this range.
- pb_utf8_strup/strdown do not use the locale (no Turkish or Lithuanian
  rules). GLib uses them when LC_CTYPE is tr, az or lt.
- test-fonts fails on unmodified code (fontconfig version differences, see above).
- `tests/golden-render.c` uses `g_object_unref` for now. Change it to the new API in Phase 7.

## Unverified changes
Windows: everything compiles and links with mingw-w64, but no Windows program was run
(no Wine). The MSVC branches are not compiled by any compiler here.
Phase 13 and 10.4: the MSVC branches of `pb_clear_pointer`, `pb_steal_pointer`, `pb_newa`,
`pango_object_clear` and `pango_object_set`; they were compiled as a copy only.
Phase 12: `pv_spawn_with_stdin` on win32 (it returns an error), `utils/viewer-util.c`
(`fork`, `execvp`), `examples/pangowin32tobmp.c`.
Phase 11: the helpers of `tests/pango-test.c` for win32 (`Sleep`, `popen`, `setenv` in
`testlanguage.c`, `mkstemp`, `opendir`). The Windows branches of `tests/test-common.c`.
Phase 10: iOS, Android and emscripten: see "iOS and Android" and "Emscripten" below.
Phase 6: `pango_language_get_default` (Windows branch with `GetUserDefaultLocaleName`), `pb_win32_error_message`, `pb_locale_to_utf8` in pango-base.c; their uses in pangowin32.c and pangowin32-fontmap.c.
Phase 3.2: these files do not build on this host. They are converted with the
same mapping as the other files.
- pango/pango-utils.c, pango-utils-internal.h, pangowin32-fontmap.c (win32 uses of
  `_pango_skip_space` and `_pango_scan_string`)
- pango/break-thai.c (libthai is not installed here)
- pango/pangowin32*.c, pango/pangowin32-dwrite-fontmap.cpp, pango/pangowin32-private.h,
  pango/pangocairo-win32font.c, pango/pangocairo-win32fontmap.c (win32)
- pango/pango-base.c: `pb_utf8_to_utf16`, the Windows branches of the number functions


## What is left (Phase 11 to Phase 13)
- Fix the callback casts that clang `-fsanitize=function` reports (cast to `PbHashFunc`,
  `PbDestroyNotify`, `PbEqualFunc` and the interface init functions), if you need that check.
- On a host with the tools: build for Windows with MSVC.  Run the Windows tests on Windows (or Wine). Only the
  mingw-w64 builds ran here (compile and link, see Phase 10.4).
- Run `tools/gen-break-table.py` and `tools/gen-emoji-table.py` with the Unicode data files.
  Their output must be the same as `pango/pango-break-table.h` and
  `pango/pango-emoji-table.h` (they are changed to write C types, but not run).
- `.gitlab-ci.yml` and `.gitlab-ci/` still install GLib. Update them.

## iOS and Android (checked on this host)
iOS (Xcode SDK 27.2, simulator runtime iOS 27.0, minimum version 16.0):
- Without Cairo, `libpango` builds for the device (`ios-arm64.ini`) and for the simulator
  (`ios-simulator-arm64.ini`, new) with `-Dcairo=disabled`. `otool -L` shows no GLib.
  `vtool` shows platform IOS and IOSSIMULATOR.
- 12 test programs that do not need Cairo ran on the booted iPhone 17 simulator with
  `xcrun simctl spawn`: all pass. `testlanguage` failed in the first run, because its
  child process (`popen`) did not get the simulator environment (`DYLD_ROOT_PATH not set`).
  It passed in the later full run.
- Cairo for iOS: the Cairo wrap (1.18.2) cannot build its Quartz backend for iOS (it needs
  `ApplicationServices`, Carbon and ATSUI). The user gave patch ideas. They are now
  `subprojects/packagefiles/cairo/ios-quartz.patch`, applied by `diff_files` in
  `subprojects/cairo.wrap`. I added the display colour space shim to `cairo-quartz.h`,
  because `cairo-quartz-surface.c` also needs it. `.gitignore` allows `subprojects/packagefiles/`.
- With the patch, `libpangocairo` with the CoreText backend builds for the device and for the
  simulator (`vtool`: IOS and IOSSIMULATOR; no GLib in `otool -L`). `pango-view` builds
  without the Cocoa viewer (`utils/meson.build`).
- Tests on the iPhone 17 simulator (27 programs): 26 pass and `test-break` aborts, with the same TODO and SKIP
  results as macOS for `test-font` (4 TODO, because the CoreText font map has no small caps
  or custom fonts) and `test-font-data`. `testiter` passes. `test-break` aborts because the simulator
  shell has no `diff`. The layout tests are not built (they need FreeType).
- Golden render: `tests/golden-compare.py` with `golden-render` run by
  `xcrun simctl spawn`. All 23 CoreText goldens are identical, byte for byte, to the macOS
  goldens. No golden changed.
- Not done: the golden and layout checks with `diff` in the simulator; a real device; an app
  bundle (the tests are command-line programs).
Android (NDK 27.3, API 24, arm64, emulator Medium_Phone API 37, arm64-v8a):
- `libpango`, `libpangoft2` and `libpangocairo` build with the wraps for Cairo, FontConfig,
  FreeType, HarfBuzz and FriBidi. `llvm-readelf -d` shows no GLib in `NEEDED`.
- Two source errors found and fixed: `program_invocation_short_name` is not declared by
  Bionic (now `getprogname`), and `liblog` was not linked (`__android_log_print`).
  One warning fixed (`names` unused in `default_log_handler`).
- Tests on the emulator with the system fonts: 29 of 34 programs pass without failure.
  `test-break`, `test-fonts`, `test-itemize` and `test-layout` skip all or most cases
  (they need the test fonts in the source tree). `test-font` and `test-font-data` fail:
  the same two fail on `main` on macOS and in the Debian container.
- `testiter` aborts on Android at `testiter.c:147` (`extents.width == x1 - x0`, 3584 against
  1183). The cause is the font, not the port. Android has no "cantarell", so Pango uses
  Noto Naskh Arabic. In a cluster of four characters (a lam-heh ligature with a shadda mark,
  width 14336), `pango_layout_iter_get_char_extents` splits the width equally (14336 / 4 =
  3584). `pango_glyph_string_index_to_x` uses the ligature caret positions of the font
  (`hb_ot_layout_get_ligature_carets`), and this font has them (1183). The test expects
  that both agree. `main` (with GLib) has the same code and the same assertion. In a Debian
  container, `main` and `glib-removal` both fail with the same numbers when Noto Naskh
  Arabic is the first font, and both pass with DejaVu. Not a regression. `golden-render`
  was not run on Android.
- The macOS gate after these changes: config A 31 OK, 1 fail, 4 skip; config B 25 OK;
  `-Dthreads=none` 30 OK, 1 fail, 4 skip. No change.

## Emscripten (checked in a container)
emscripten 7.0.1 (image `emscripten/emsdk`, arm64), Meson 1.12.1, tests run with Node 24.
- With `-Ddefault_library=static` and `-pthread`, `libpango`, `libpangoft2`, `libpangocairo`,
  the three tools and all test programs build, with the wraps for Cairo, FontConfig,
  FreeType, HarfBuzz and FriBidi. The `.wasm` files have no GLib import (the only match
  for "g_" is `emscripten_check_blocking_allowed`). Both `-Dthreads=auto` (POSIX) and
  `-Dthreads=none` build and give the same test results.
- FOUND and FIXED: wasm traps (`null function or function signature mismatch`) when code
  calls a function through a pointer with another number of arguments. `pb_slist_free_full`
  and `pb_list_free_full` cast a one-argument function to `PbFunc`, and
  `pango_attr_list_copy` cast `pango_attribute_copy` to `PbCopyFunc`. The foreach-then-free
  sites now use `pb_slist_free_full` and `pb_list_free_full`. Clang
  `-Wcast-function-type-strict` on the macOS build lists the other casts. All keep the same
  number of arguments and the same wasm types (pointers, `int`, `bool`), so they are safe
  on wasm. They stay as the optional clean-up.
- The tests no longer start the `diff` program. `diff_with_file` and `diff_bytes` in
  `tests/test-common.c` compare the texts in the process (ignore case, like `diff -i`; ignore
  carriage returns on Windows only, like `--strip-trailing-cr`). A reference file that cannot
  be read is now an error (before: the test passed without a message). On wasm, `test-layout`
  sets the language "en-us" (the C library of emscripten has no en_US locale), and
  `testlanguage` skips (it needs `popen`). Checked: a changed reference file makes
  `markup-parse` fail, and the macOS results do not change.
- Results with Node (`meson test`, 35 tests): 29 OK, 3 fail, 3 skip.
  - Fail as on `main` on Linux: `test-font` (small caps) and `test-font-data`.
  - `golden-render-fc` fails under `meson test` only because the Python script cannot start
    the `.js` file. With a wrapper script that runs `node golden-render.js`, all 23
    fontconfig goldens are identical, byte for byte. No golden changed.
  - `-Dthreads=none`: 28 OK, same 3 fail.
  - `markup-parse`, `test-break`, `test-fonts` and `test-layout` run on wasm and pass.
- Not done: a browser run (`-sNODERAWFS` is for Node only).

## GitHub Actions (build and release)
Files: `.github/workflows/build.yml`, `build-aux/ci/build.sh`, `build-aux/ci/check-tests.py`,
`build-aux/ci/known-failures.txt`. The workflow runs on each push to `glib-removal` and by hand.
It builds each target, uploads the archives, and the last job replaces the release `latest`
(delete, then create, with `SHA256SUMS`). The release job runs only for `glib-removal`.
Run `build-aux/ci/build.sh TARGET --test` on your own computer to test a target.
- Targets: `linux-x86_64`, `linux-arm64` (Ubuntu 26.04), `macos-arm64`, `macos-x86_64`
  (cross-built), `ios`, `ios-simulator`, `android-arm64`, `android-x86_64` (NDK),
  `wasm` (emscripten 7.0.1 in a container), `windows-mingw-x86_64` (MSYS2 UCRT64),
  `windows-mingw-arm64` (MSYS2 CLANGARM64), `windows-msvc-x64`, `windows-msvc-x86`.
  UCRT64 is the environment that MSYS2 recommends, and it uses the same C runtime as MSVC.
  MINGW64 (msvcrt) and MINGW32 (i686) are not built.
- Each archive has Pango and the libraries that it needs (Cairo, HarfBuzz, FriBidi, FontConfig,
  FreeType, Pixman, libpng, zlib, expat), as shared and static libraries, from the wraps in
  `subprojects/`. Apple libraries use `@rpath` names. The script fails if a Pango library
  needs GLib.
- Lessons from the local runs: `--wrap-mode=forcefallback` builds GLib (the optional GLib
  lookups of Pixman), so the script forces the wraps only for the direct libraries
  (`--force-fallback-for`). It also sets the `harfbuzz:glib` and `harfbuzz:gobject` options
  to disabled, and an empty `PKG_CONFIG_LIBDIR`. Homebrew HarfBuzz was found with CMake, not
  with pkg-config. pango-view is not built for iOS (it needs AppKit).
- `known-failures.txt` has the tests that fail in the same way on `main`: `test-font` and
  `test-font-data` on Linux and wasm, and `golden-render-fc` on wasm (the Python script cannot
  start a `.js` file under Meson). Every other failure fails the job. A job that fails still
  uploads its archive, and the release uses the archives that exist.
- Run locally with `build.sh`: macos-arm64 with tests (25 OK, 4 skip), macos-x86_64, ios,
  ios-simulator, android-arm64, android-x86_64 (build only), linux-arm64 in Ubuntu 26.04 with
  tests (27 OK, 6 skip, 2 known failures), wasm in the emsdk container with tests (29 OK, 3 skip,
  3 known failures). `actionlint` reports no problem except that its list of runner labels
  does not have `ubuntu-26.04` and `ubuntu-26.04-arm`.
- First run on GitHub (logs in a local download): Linux (x86_64, arm64), Android (arm64,
  x86_64) and wasm passed, and the release `latest` was created with those archives. Windows
  MSYS2 (UCRT64 and CLANGARM64): the code compiled, linked and ran on Windows for the first time;
  20 tests passed, 4 failed in both: `test-base` and `test-base-de` (`/base/misc`),
  `markup-parse` and `test-break`. Windows MSVC (x64, x86): both stopped at the setup, because
  the `link.exe` of Git for Windows came before the linker of Visual C++. No logs for the macOS
  and iOS jobs.
- Fixes after that run (NOT verified on Windows or GitHub yet):
  - `pb_build_filename` now accepts "/" and "\\" as separators on Windows and writes "\\"
    (as GLib does). The test expects the separator of the system. Cause: read from the code.
  - `.gitattributes` with `* text=auto eol=lf`. The multi-line markup files failed and the
    one-line files passed, which fits CRLF from the Windows checkout. This is a guess: the
    log has no test message. `check-tests.py` now prints the output of each failed test, so
    the next run shows the real cause if the guess is wrong.
  - `build.sh` makes the archive before it runs the tests, so a test failure does not hide it.
  - The MSVC jobs remove `/usr/bin/link.exe` of Git.
- Second run on GitHub: Windows MSYS2 UCRT64 is green (24 OK, 4 skip, archive uploaded), so the
  separator fix and the LF fix worked. Linux, Android and wasm are as before. CLANGARM64: only
  `test-base` failed, with a crash in `/base/numbers` and no message. Likely cause (not proven):
  `test_numbers` kept the pointer from `setlocale (LC_ALL, NULL)` and used it after another
  `setlocale` call, which can overwrite or free it. Now the test copies the string. MSVC (x64,
  x86): the first error is `max_align_t` not declared in `pango-base-thread.c` (`<stddef.h>` is
  now included). Ninja stopped at that file, so `build.sh` now uses `-k0` to list all the files
  that fail in one run. These fixes are NOT verified on Windows yet. Still no logs for the
  macOS and iOS jobs.
- Third run on GitHub: both MSYS2 jobs are green (UCRT64 and CLANGARM64: 24 OK, 4 skip each), so
  the `setlocale` fix was right. Linux, Android and wasm are as before. MSVC (x64, x86) still
  fails. With `-k0` the log showed three errors: `max_align_t` is not declared (MSVC defines it in
  strict C11 mode only, and `_Alignas` has the same limit), and `tests/pango-test.c` includes
  `dirent.h`, which MSVC does not have. Fixes: `RcBox` uses a union with the strictest alignment,
  `pango_test_list_dir` uses `FindFirstFileA` on Windows (the MSYS2 jobs run it), `pango_test_open_tmp`
  uses `_mktemp_s` and `_open` on Windows, and `unistd.h` is guarded in `dump-boundaries.c`.
  NOT verified with MSVC: more errors may be behind these.
- Fourth run on GitHub: both MSYS2 jobs stay green. MSVC (x64) now compiles every file, for the
  first time. The only errors left were link errors: `pb_utf8_skip`, a data table exported with
  `__declspec(dllexport)`, is not found in `libpangocairo` and in three tests. A module that
  uses data from another DLL needs `dllimport` on MSVC (MinGW does it by itself). Fix:
  `pb_utf8_char_len` is a `static inline` function with the same result for all 256 byte values
  (compared with the table by a test program), and the table is gone. NOT verified with MSVC:
  tests may still fail there.
- Fifth run on GitHub: the release now has 8 archives (Android x2, Linux x2, wasm, iOS device, and
  both MSYS2 zips). The `ios` job ran and passed. No logs for `macos-arm64`, `macos-x86_64` and
  `ios-simulator`. MSVC (x64, x86) compiles, and the link of `pango-view` and `testattributes`
  failed: the `pb_enum_table_*` tables are exported data, as `pb_utf8_skip` was. The generator
  `tools/gen-enum-tables.py` now gives a function `pb_enum_table_get_<Type>` and `PB_ENUM_TABLE`
  calls it. `libpango` exports no data symbol now (checked with `nm` on macOS). NOT verified with
  MSVC. The UCRT64 build has a harmless GCC warning for `%zu` (`PB_SIZE_FORMAT`): the format
  checker of GCC does not know it for the Windows printf, and the UCRT runtime does.
- Sixth run on GitHub: MSVC (x64 and x86) now compiles and links everything. `meson install` stopped:
  `File 'subprojects/freetype/freetype.lib' could not be found` (the FreeType wrap with
  `default_library=both` on MSVC). The MSVC targets now build without FreeType and FontConfig
  (`-Dfreetype=disabled -Dfontconfig=disabled -Dcairo:freetype=disabled -Dcairo:fontconfig=disabled
  -Dharfbuzz:freetype=disabled`), so the MSVC archive has no `libpangoft2`. The Win32 and
  DirectWrite backends do not need them. The option names were checked with a mingw `meson setup`.
  The MSVC tests have not run yet. In this run no macOS job (not even iOS) has a log, and the
  release has the 7 other archives.
- Seventh run on GitHub: all macOS and iOS jobs ran, and the release has 12 archives (Android x2,
  iOS device and simulator, Linux x2, macOS x86_64, wasm, MSYS2 x2, MSVC x64 and x86). MSVC builds,
  installs and archives. Two problems: (1) all 28 MSVC tests died with 0xC0000409 before any
  output. Cause: `setvbuf (stdout, NULL, _IOLBF, 0)` in `pango_test_init`; the Microsoft C library
  needs a size of at least 2 for `_IOLBF` and aborts for 0 (MinGW does not). Now the size is 4096.
  (2) `macos-arm64` failed with `cross[@]: unbound variable`: the runner uses `/bin/bash` 3.2, where
  `set -u` makes an empty array an error. The script uses `${cross[@]+"${cross[@]}"}` now. Checked
  by running the script with the `/bin/bash` 3.2 of this Mac (it failed before, and passes now).
  NOT verified with MSVC: the tests can fail for other reasons.
- Eighth run on GitHub: all 13 archives are in the release. MSVC x64 is green (24 OK, 4 skip), as
  are the MSYS2 jobs. `macos-arm64`: 24 OK, but `golden-render-coretext` failed for all 23
  images (27 to 67609 pixels). It passes on the machine where the goldens were made (macOS 27)
  with the same script, and the runner is macOS 15. Likely cause (not proven): CoreText draws text
  differently in different macOS versions. STOPPED: no golden was changed and no test was
  disabled. Waiting for a decision (use a newer runner, or list the test in `known-failures.txt`
  with this reason).
- Decision for the CoreText goldens (the user left it to me): the macOS jobs use the runner
  `macos-26` (was `macos-15`), the newest image and the nearest to the machine where the goldens
  were made (macOS 27.0.1, build 26A434). No golden was changed and no test was disabled. If the
  goldens still differ on `macos-26`, the next step is to list `golden-render-coretext` for macOS
  in `build-aux/ci/known-failures.txt` with the reason "the goldens depend on the macOS version".
- MSVC x86: 10 of 28 tests crash with 0xC0000005 (x64 does not). Likely cause (not proven):
  `FlsAlloc ((PFLS_CALLBACK_FUNCTION) key->notify)` casts a C-convention function to the
  NTAPI (`__stdcall`) callback, which breaks the stack on 32-bit x86 when a thread ends. Now the
  value is stored in a box with its notify function, and a real NTAPI function calls it. It is
  the only cast to a Windows callback type in the tree. Compiled with the x86_64 and i686 mingw-w64
  compilers. NOT verified on Windows.
- Still NOT RUN: the macOS and iOS jobs and the MSVC compile on GitHub. The names of the runner
  labels and the versions of the actions
  (`actions/checkout@v4`, `upload-artifact@v4`, `download-artifact@v4`, `msys2/setup-msys2@v2`,
  `ilammy/msvc-dev-cmd@v1`, `actions/setup-python@v5`) are from memory. The MSVC jobs can fail
  (`continue-on-error`): the MSVC branches of the code were never compiled. The Linux archives
  have no RPATH: set `LD_LIBRARY_PATH` to use the programs in `bin/`. The wrap of libpng tries
  `zlib.net/zlib-1.3.2.tar.xz` (HTTP 404) several times before it uses another source: it only
  makes the Windows builds slower.

## Final acceptance (Phase 13)
- GLib-free check of section 2.5: `otool -L` and `nm -u` on the three libraries and on the
  three tools, in the three build directories: no GLib. `grep` for GLib includes and names
  in `pango/`, `utils/`, `tests/`, `tools/` and `examples/`: none (only comments).
- GLib hidden from pkg-config: a directory with the `.pc` files of the host without the
  GLib ones, with `harfbuzz.pc` without `glib-2.0` in `Requires.private`. Config A, B and
  `-Dthreads=none` configure, build and pass all tests (except the baseline `test-fonts`).
  The compile commands have no `glib` text.
- Tests: config A 31 OK, 1 fail (`test-fonts`, as in the baseline), 4 skip; config B 25 OK,
  0 fail, 4 skip; `-Dthreads=none` 30 OK, 1 fail (`test-fonts`), 4 skip. The golden render
  tests and the layout, break, markup and itemize goldens did not change.
- Compiler warnings after a clean build: config A 10, config B 9 (the baseline
  after Phase 1.1 was 14 and 13). All are in files that were not changed by the
  Phase 11 work (`pango/shape.c`, `pangofc-fontmap.c`, `pangocoretext-fontmap.c`,
  `pango-script.c`).
- iOS and Android: see "iOS and Android" below.

## Public API changes (porting guide)
Removed:
- The Xft backend (`pangoxft.h`, all `pango_xft_*` functions and `PANGO_XFT_*` macros), the
  engine and module API (`PangoEngine*`, `pango_find_map`, `pango_map_get_engine(s)`,
  `pango_module_register`, `PANGO_MODULE_*`, `pango_font_find_shaper`,
  `pango_font_map_get_shape_engine_type`, `PANGO_RENDER_TYPE_*`), `pango-ot.h` (all
  `pango_ot_*` functions, `PangoOTInfo`, `PangoOTRuleset` and `PANGO_OT_*`), the
  introspection data and the gi-docgen build.
- `PangoAnalysis` has no `shape_engine` and no `lang_engine`. It has `size_font`.
- The `GListModel` interface of font maps and families, and the properties `item-type`,
  `n-items`, `name`, `is-monospace` and `is-variable`. Use `pango_font_map_list_families()`
  and `pango_font_family_list_faces()`.
- `pango_parse_enum`, `pango_trim_string`, `pango_split_file_list`, `pango_read_line`,
  `pango_skip_space`, `pango_scan_word`, `pango_scan_string`, `pango_scan_int`.
- All `*_get_type()` functions of boxed types and enums, `pango-enum-types.h`, the
  `g_autoptr` cleanup macros, and `pango_layout_deserialize_error_quark()`.
Changed:
- `GObject` is `PangoObject`. `g_object_ref/unref/new` are `pango_object_ref/unref/new`.
  Properties are gone: `PangoFcFont` gets its pattern and font map from the font map.
  `PangoFontClass` and `PangoFontMapClass` have the former private functions as members.
- Types: `gboolean` is `bool`, `GSList` is `PangoSList`, `GList` is `PangoList`, `GError` is
  `PangoError` with an integer domain (`PANGO_ERROR_DOMAIN_*`), `GBytes` is `hb_blob_t`,
  `GMarkupParseContext` is `PangoMarkupParser`, `gunichar` is `uint32_t`, and so on.
- `pango_markup_parser_new()` returns a `PangoMarkupParser`. Use `pango_markup_parser_feed()`
  and `pango_markup_parser_free()`.
- `pango_language_get_default()` is no longer a const function.
- The interfaces `PangoCairoFont` and `PangoCairoFontMap` are interface types of the object
  system. Their vtables are members of the class structs.
Added:
- `pango/pango-object.h`, `pango/pango-error.h`, `pango/pango-log.h`,
  `pango_set_log_handler()`, `pango_language_set_default()`, `pango_object_get_data()`,
  `pango_object_set_data()`, `pango_object_set_data_full()`, `pango_object_clear()`,
  `pango_object_set()`, `pango_object_is_a()`, `pango_object_get_type_of()`,
  `pango_object_add_weak_pointer()`, `pango_object_remove_weak_pointer()`,
  `pango_type_name()`, `pango_type_is_a()`, `pango_type_register_static()`, the
  `PANGO_DEFINE_TYPE*` macros, `pango_slist_free()`, `pango_slist_free_full()`,
  `pango_list_free()`, `pango_list_free_full()`, `pango_error_free()`,
  `pango_markup_parser_feed()`, `pango_markup_parser_free()`.

The full lists come from `git diff main -- 'pango/*.h'`. A comparison of the names in
the installed headers of main and of this branch gives 178 names removed (mostly the
Xft, OpenType, engine and `*_get_type` names above) and 96 names added.

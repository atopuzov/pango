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
Phase 11: the helpers of `tests/pango-test.c` for win32 (`Sleep`, `popen`, `setenv` in
`testlanguage.c`, `mkstemp`, `opendir`). The Windows branches of `tests/test-common.c`.
Phase 10: `build-aux/cross/wasm32-emscripten.ini`, `build-aux/cross/android-arm64.ini`, `build-aux/android/fonts.conf`, `build-aux/cross/ios-arm64.ini` (configured only).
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
- Phase 12: port `utils/pango-view` and `utils/pango-list` (`GOption`, the cocoa viewer
  with `GResource`), and enable `subdir('utils')` again. Port `examples/`.
- Phase 13: run the checks of section 2.5 on a host with a HarfBuzz without GLib. Check
  the iOS cross build with wraps. Check the Windows files with a compiler.

## Public API changes (porting guide)
Removed:
- The Xft backend (`pangoxft.h`), the engine and module API (`PangoEngine*`,
  `pango_font_find_shaper`, `pango_font_map_get_shape_engine_type`,
  `PANGO_RENDER_TYPE_*`), `pango-ot.h`, the introspection data and the gi-docgen build.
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
  `pango_object_set_data()`, `pango_slist_free()`, `pango_list_free()`, `pango_error_free()`.

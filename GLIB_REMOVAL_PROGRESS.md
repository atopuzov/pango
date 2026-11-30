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
  /fontsets/mono2). The test sets `FONTCONFIG_FILE=/etc/fonts/fonts.conf`.
  That file does not exist on this host (Homebrew uses
  `/opt/homebrew/etc/fonts/fonts.conf`).

## Steps
- Phase 0.1 — done
- Phase 0.2 — done
- Phase 0.3 — done (test-fonts is a known failure)

## Known issues / deviations
- test-fonts fails on unmodified code (see above).

## Unverified changes
(none yet)

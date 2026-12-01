#!/usr/bin/env bash
# Build Pango and its libraries for one target, and put the result in an archive.
#
#   build-aux/ci/build.sh TARGET [--test]
#
# TARGET is one of:
#   linux-x86_64 linux-arm64          FontConfig and FreeType, on a Linux host
#   macos-arm64 macos-x86_64          CoreText
#   ios ios-simulator                 CoreText, static and shared (needs Xcode)
#   android-arm64 android-x86_64      FontConfig and FreeType (needs the NDK)
#   wasm                              Emscripten, static libraries (needs emcc)
#   windows-mingw-x86_64              MSYS2 UCRT64 (run it in an MSYS2 shell)
#   windows-mingw-arm64               MSYS2 CLANGARM64 (run it in an MSYS2 shell)
#   windows-msvc-x64 windows-msvc-x86 Microsoft Visual C++ (run it in a bash
#                                     with the Visual Studio environment)
#
# Meson builds Cairo, HarfBuzz, FriBidi, FontConfig, FreeType and the
# libraries that these need from the wraps in subprojects/. The archive has
# Pango and all of them (headers, shared and static libraries), because a
# static library needs the others to link.
#
# Variables:
#   CI_WORK      the work directory (default: _ci/TARGET in the source tree)
#   CI_DIST      the directory for the archive (default: _ci/dist)
#   ANDROID_NDK  the NDK (Android targets). The default is ANDROID_NDK_LATEST_HOME,
#                ANDROID_NDK_ROOT or ANDROID_NDK_HOME.
#   ANDROID_API  the Android API level (default: 24)
#
# With --test, the script runs the test suite on targets that can run it. It
# fails for each test that fails, except the failures in known-failures.txt.

set -euo pipefail

target="${1:?usage: build.sh TARGET [--test]}"
run_tests=0
[ "${2:-}" = "--test" ] && run_tests=1

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
root="$(cd "$here/../.." && pwd)"
work="${CI_WORK:-$root/_ci/$target}"
dist="${CI_DIST:-$root/_ci/dist}"
build="$work/build"
stage="$work/pango-$target"

# A path in the form that Meson and the compilers of the host understand.
native_path () {
  if command -v cygpath >/dev/null 2>&1; then cygpath -m "$1"; else printf '%s\n' "$1"; fi
}

python=python3
command -v python3 >/dev/null 2>&1 || python=python

rm -rf "$work"
mkdir -p "$work" "$dist" "$work/no-pkgconfig"

# Do not use the libraries of the host. Meson builds them from the wraps. HarfBuzz,
# Cairo and FontConfig use GLib and other libraries if they find them.
export PKG_CONFIG_LIBDIR="$work/no-pkgconfig"
export PKG_CONFIG_PATH=

meson_args=(
  --buildtype=release
  # Use the wraps for these libraries, not the libraries of the host. Do not force all of them:
  # the optional GLib lookups of Pixman and others would build GLib.
  --force-fallback-for=harfbuzz,fribidi,fontconfig,freetype2,cairo,pixman-1,libpng,zlib,expat,libxml-2.0
  -Ddefault_library=both
  -Dbuild-examples=false
  -Dlibthai=disabled
  -Dcairo=enabled
  -Dcairo:glib=disabled
  -Dcairo:tests=disabled
  -Dcairo:xlib=disabled
  -Dcairo:xcb=disabled
  -Dpixman:tests=disabled
  -Dpixman:demos=disabled
  -Dpixman:gtk=disabled
  -Dpixman:libpng=disabled
  -Dfreetype:tests=disabled
  -Dfontconfig:tests=disabled
  -Dfontconfig:doc=disabled
  -Dharfbuzz:glib=disabled
  -Dharfbuzz:gobject=disabled
  -Dharfbuzz:cairo=disabled
  -Dharfbuzz:icu=disabled
  -Dharfbuzz:chafa=disabled
  -Dharfbuzz:tests=disabled
  -Dharfbuzz:utilities=disabled
  -Dharfbuzz:docs=disabled
  -Dharfbuzz:introspection=disabled
  -Dfribidi:docs=false
  -Dfribidi:tests=false
  -Dfribidi:bin=false
)
cross=()
can_test=1
archive=tar

android_cross () {
  # The cross file of the repository, with the NDK, the host and the target of this run.
  local abi="$1" cpu_family="$2" cpu="$3"
  local ndk="${ANDROID_NDK:-${ANDROID_NDK_LATEST_HOME:-${ANDROID_NDK_ROOT:-${ANDROID_NDK_HOME:-}}}}"
  [ -n "$ndk" ] || { echo "Set ANDROID_NDK to the NDK directory" >&2; exit 2; }
  local tag
  case "$(uname -s)" in
    Darwin) tag=darwin-x86_64 ;;
    *)      tag=linux-x86_64 ;;
  esac
  sed -e "s#^ndk = .*#ndk = '$ndk'#" \
      -e "s#^host_tag = .*#host_tag = '$tag'#" \
      -e "s#^target = .*#target = '$abi'#" \
      -e "s#^api = .*#api = '${ANDROID_API:-24}'#" \
      -e "s#^cpu_family = .*#cpu_family = '$cpu_family'#" \
      -e "s#^cpu = .*#cpu = '$cpu'#" \
      "$root/build-aux/cross/android-arm64.ini" > "$work/android.ini"
  cross=(--cross-file "$work/android.ini")
}

case "$target" in
  linux-x86_64|linux-arm64)
    meson_args+=(-Dfontconfig=enabled -Dfreetype=enabled)
    ;;
  macos-arm64|macos-x86_64)
    meson_args+=(-Dfontconfig=disabled -Dfreetype=disabled)
    if [ "$target" = macos-x86_64 ] && [ "$(uname -m)" != x86_64 ]; then
      cat > "$work/macos-x86_64.ini" <<'EOF'
[binaries]
c = ['clang', '-arch', 'x86_64']
cpp = ['clang++', '-arch', 'x86_64']
objc = ['clang', '-arch', 'x86_64']
ar = 'ar'
strip = 'strip'
pkg-config = 'false'

[built-in options]
c_args = ['-mmacosx-version-min=11.0']
cpp_args = ['-mmacosx-version-min=11.0']
objc_args = ['-mmacosx-version-min=11.0']
c_link_args = ['-mmacosx-version-min=11.0']
cpp_link_args = ['-mmacosx-version-min=11.0']

[host_machine]
system = 'darwin'
subsystem = 'macos'
kernel = 'xnu'
cpu_family = 'x86_64'
cpu = 'x86_64'
endian = 'little'
EOF
      cross=(--cross-file "$work/macos-x86_64.ini")
      can_test=0
    fi
    ;;
  ios)
    cross=(--cross-file "$root/build-aux/cross/ios-arm64.ini")
    meson_args+=(-Dcairo:quartz=enabled -Dbuild-testsuite=false)
    can_test=0
    ;;
  ios-simulator)
    cross=(--cross-file "$root/build-aux/cross/ios-simulator-arm64.ini")
    meson_args+=(-Dcairo:quartz=enabled -Dbuild-testsuite=false)
    can_test=0
    ;;
  android-arm64)
    android_cross aarch64-linux-android aarch64 aarch64
    meson_args+=(-Dfontconfig=enabled -Dfreetype=enabled -Dbuild-testsuite=false)
    can_test=0
    ;;
  android-x86_64)
    android_cross x86_64-linux-android x86_64 x86_64
    meson_args+=(-Dfontconfig=enabled -Dfreetype=enabled -Dbuild-testsuite=false)
    can_test=0
    ;;
  wasm)
    # Emscripten has no shared libraries. The file wasm32-emscripten.ini sets -pthread
    # and Node as the program to run the tests.
    cross=(--cross-file "$root/build-aux/cross/wasm32-emscripten.ini")
    meson_args=("${meson_args[@]/-Ddefault_library=both/-Ddefault_library=static}")
    meson_args+=(-Dfontconfig=enabled -Dfreetype=enabled)
    ;;
  windows-mingw-x86_64|windows-mingw-arm64)
    # The compiler of the MSYS2 shell. Cairo does not build its own DirectWrite file with
    # the headers of mingw-w64, so it is off (the Pango DirectWrite code is on).
    meson_args+=(-Dcairo:dwrite=disabled)
    archive=zip
    ;;
  windows-msvc-x64|windows-msvc-x86)
    # The Win32 and DirectWrite backends do not need FreeType and FontConfig, so MSVC does not
    # build them (and not libpangoft2). With default_library=both the FreeType wrap needs an
    # import library that MSVC does not make, and "meson install" stops.
    meson_args+=(--vsenv -Dfreetype=disabled -Dfontconfig=disabled
                 -Dcairo:freetype=disabled -Dcairo:fontconfig=disabled -Dharfbuzz:freetype=disabled)
    archive=zip
    ;;
  *)
    echo "Unknown target: $target" >&2
    exit 2
    ;;
esac

if [ "$run_tests" = 0 ] || [ "$can_test" = 0 ]; then
  case " ${meson_args[*]} " in
    *" -Dbuild-testsuite="*) ;;
    *) meson_args+=(-Dbuild-testsuite=false) ;;
  esac
else
  meson_args+=(-Dbuild-testsuite=true)
fi

echo "::group::meson setup ($target)"
# ${cross[@]+...}: an empty array is an error with "set -u" in bash 3.2 (macOS /bin/bash).
meson setup "$build" "$root" ${cross[@]+"${cross[@]}"} "${meson_args[@]}" -Dprefix="$(native_path "$stage")" -Dlibdir=lib
echo "::endgroup::"

echo "::group::build ($target)"
# Keep going after an error: the log then shows all the files that fail.
meson compile -C "$build" --ninja-args=-k0
echo "::endgroup::"

echo "::group::install ($target)"
meson install -C "$build" --no-rebuild
echo "::endgroup::"

# Meson writes the full path of the prefix as the name of each library on Apple systems.
# Use @rpath, so that the archive works in any directory.
fix_install_names () {
  local f dep
  while IFS= read -r f; do
    file "$f" | grep -q Mach-O || continue
    case "$f" in
      *.dylib)
        install_name_tool -id "@rpath/$(basename "$f")" "$f"
        install_name_tool -add_rpath @loader_path "$f" 2>/dev/null || true
        ;;
      *)
        install_name_tool -add_rpath @loader_path/../lib "$f" 2>/dev/null || true
        ;;
    esac
    while IFS= read -r dep; do
      install_name_tool -change "$dep" "@rpath/$(basename "$dep")" "$f"
    done < <(otool -L "$f" | awk 'NR>1 {print $1}' | grep "^$stage/" || true)
    codesign -f -s - "$f" 2>/dev/null || true
  done < <(find "$stage/lib" "$stage/bin" -type f ! -type l 2>/dev/null)
}
case "$target" in
  macos-*|ios|ios-simulator) fix_install_names ;;
esac

# Pango must not need GLib at run time. Look at the shared libraries that were built.
check_no_glib () {
  local f deps found=0
  while IFS= read -r f; do
    deps=""
    if command -v otool >/dev/null 2>&1 && file "$f" | grep -q Mach-O; then
      deps="$(otool -L "$f" 2>/dev/null || true)"
    elif command -v objdump >/dev/null 2>&1; then
      deps="$(objdump -p "$f" 2>/dev/null | grep -E 'NEEDED|DLL Name' || true)"
    elif command -v llvm-objdump >/dev/null 2>&1; then
      deps="$(llvm-objdump -p "$f" 2>/dev/null | grep -E 'NEEDED|DLL Name' || true)"
    elif command -v dumpbin >/dev/null 2>&1; then
      deps="$(dumpbin //dependents "$(native_path "$f")" 2>/dev/null || true)"
    else
      echo "Warning: no tool to look at the dependencies of $f" >&2
    fi
    if printf '%s\n' "$deps" | grep -Eqi 'glib|gobject|gio-2|gmodule'; then
      echo "ERROR: $f depends on GLib" >&2
      found=1
    fi
  done < <(find "$stage" -type f \( -name 'libpango*.so*' -o -name 'libpango*.dylib' -o -name 'libpango*.dll' -o -name 'pango*.dll' \) ! -type l)
  return $found
}
check_no_glib

# The archive.
name="pango-$target"
case "$archive" in
  zip)
    if command -v zip >/dev/null 2>&1; then
      (cd "$work" && rm -f "$dist/$name.zip" && zip -qr "$dist/$name.zip" "$name")
    else
      # The Windows runners without zip: use PowerShell.
      powershell -NoProfile -Command "Compress-Archive -Path '$(native_path "$stage")' -DestinationPath '$(native_path "$dist")/$name.zip' -Force"
    fi
    ;;
  tar)
    tar -C "$work" -czf "$dist/$name.tar.gz" "$name"
    ;;
esac
ls -l "$dist"

# Run the tests after the archive, so that a failed test does not stop the archive.
if [ "$run_tests" = 1 ] && [ "$can_test" = 1 ]; then
  echo "::group::tests ($target)"
  set +e
  meson test -C "$build" --suite pango --print-errorlogs --no-rebuild
  set -e
  echo "::endgroup::"
  "$python" "$here/check-tests.py" "$build/meson-logs/testlog.json" "$here/known-failures.txt" "$target"
fi

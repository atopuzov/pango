test_cflags = [
  '-DSRCDIR=@0@'.format(meson.current_source_dir()),
]

if host_system == 'windows'
  test_cflags += '-DHAVE_WIN32'
elif host_system == 'darwin' and subsystem == 'macos'
  test_cflags += '-DHAVE_CARBON'
endif

test_env = environment()
test_env.set('srcdir', meson.current_source_dir())
test_env.set('G_TEST_SRCDIR', meson.current_source_dir())
test_env.set('G_TEST_BUILDDIR', meson.current_build_dir())
test_env.set('PANGO_TEST_SRCDIR', meson.current_source_dir())
test_env.set('PANGO_TEST_BUILDDIR', meson.current_build_dir())
test_env.set('LC_ALL', 'en_US.UTF-8')
test_env.set('FONTCONFIG_FILE', '/etc/fonts/fonts.conf')

# The test harness. It uses the base layer, which libpango exports.
pango_test_lib = static_library('pango-test', 'pango-test.c',
                                dependencies: [ libpango_dep, harfbuzz_dep ],
                                include_directories: [ root_inc, pango_inc ],
                                c_args: common_cflags + test_cflags)
pango_test_dep = declare_dependency(link_with: pango_test_lib,
                                    include_directories: [ pango_inc ])

tests = [
  [ 'test-coverage' ],
  [ 'testboundaries' ],
  [ 'testboundaries_ucd' ],
  [ 'testcolor' ],
  [ 'testscript' ],
  [ 'testlanguage' ],
  [ 'testmatrix' ],
  [ 'testtabs' ],
]

# deps for test-common.c. TEMPORARY (until Phase 11): it uses GObject for script names.
common_deps = [ gobject_dep ]

if host_system == 'windows'
  common_deps += [ libpangowin32_dep ]
endif

if build_pangoft2
  test_cflags += '-DHAVE_FREETYPE'
  tests += [
  ]
  common_deps += [ libpangoft2_dep ]
endif

if cairo_dep.found()
  test_cflags += '-DHAVE_CAIRO'
  tests += [
    [ 'test-font-data', [ 'test-font-data.c', 'test-common.c' ], [ libpangocairo_dep ] + common_deps ],
    [ 'test-bidi', [ 'test-bidi.c' ], [ libpangocairo_dep ] ],
    [ 'testcontext', [ 'testcontext.c' ], [ libpangocairo_dep ] ],
    [ 'testiter', [ 'testiter.c' ], [ libpangocairo_dep ] ],
    [ 'test-ellipsize', [ 'test-ellipsize.c' ], [ libpangocairo_dep ] ],
    [ 'markup-parse', [ 'markup-parse.c' , 'test-common.c' ], [ libpangocairo_dep ] + common_deps ],
    [ 'test-itemize', [ 'test-itemize.c', 'test-common.c' ], [ libpangocairo_dep ] + common_deps ],
    [ 'test-shape', [ 'test-shape.c', 'test-common.c' ], [ libpangocairo_dep ] + common_deps ],
    [ 'test-font', [ 'test-font.c', 'test-common.c' ], [ libpangocairo_dep ] + common_deps ],
    [ 'testattributes', [ 'testattributes.c', 'test-common.c' ], [ libpangocairo_dep ] + common_deps ],
    [ 'cxx-test', [ 'cxx-test.cpp' ], [ libpangocairo_dep, gobject_dep, harfbuzz_dep ] ],
    [ 'test-harfbuzz', [ 'test-harfbuzz.c' ], [ libpangocairo_dep, gobject_dep, harfbuzz_dep ] ],
    [ 'test-break', [ 'test-break.c', 'test-common.c', 'validate-log-attrs.c' ], [libpangocairo_dep, glib_dep, harfbuzz_dep ] + common_deps ],
  ]

  if build_pangoft2
    tests += [
      [ 'testmisc', [ 'testmisc.c' ], [ libpangocairo_dep, libpangoft2_dep, glib_dep, harfbuzz_dep ] ],
      [ 'testserialize', [ 'testserialize.c' ], [ libpangocairo_dep, libpangoft2_dep ] ],
    ]

    if true
      tests += [
        [ 'test-layout', [ 'test-layout.c', 'test-common.c' ], [ libpangocairo_dep, libpangoft2_dep ] + common_deps ],
        [ 'test-layout2', [ 'test-layout2.c'], [ libpangocairo_dep, libpangoft2_dep ] + common_deps ],
        [ 'test-fonts', [ 'test-fonts.c', 'test-common.c' ], [ libpangocairo_dep, libpangoft2_dep ] + common_deps ],
        [ 'test-no-fonts', [ 'test-no-fonts.c' ], [ libpangocairo_dep, libpangoft2_dep ] ],
      ]
    endif
  endif

  if false and host_system != 'darwin'
    tests += [
      [ 'testrandom', [ 'testrandom.c' ], [ libpangocairo_dep ] ],
    ]
  endif

  if pango_cairo_backends.contains('png') and threads_opt != 'none'
    tests += [
      [ 'test-pangocairo-threads', [ 'test-pangocairo-threads.c' ], [ libpangocairo_dep, cairo_dep ] ],
    ]
  endif
endif

gen_all_unicode = files([ 'gen-all-unicode.py' ])

custom_target('all-unicode',
              output: 'all-unicode.txt',
              command: [
                gen_all_unicode, '@OUTPUT@'
              ])

# The base layer is compiled into the test: it is exported from libpango
# only for the other Pango libraries.
test_base = executable('test-base',
                       [ 'test-base.c', '../pango/pango-base.c' ],
                       dependencies: [ glib_dep, gobject_dep ],
                       include_directories: [ root_inc, pango_inc ],
                       c_args: common_cflags + test_cflags)
test('test-base', test_base,
     args: ['-k', '--tap'],
     env: test_env,
     suite: 'pango',
     protocol: 'tap')

test_markup_parser = executable('test-markup-parser',
                                [ 'test-markup-parser.c', '../pango/pango-markup-parser.c',
                                  '../pango/pango-base.c', '../pango/pango-unicode.c' ],
                                dependencies: [ glib_dep, gobject_dep, harfbuzz_dep ],
                                include_directories: [ root_inc, pango_inc ],
                                c_args: common_cflags + test_cflags)
test('test-markup-parser', test_markup_parser,
     args: ['-k', '--tap'],
     env: test_env,
     suite: 'pango',
     protocol: 'tap')

test_base_thread = executable('test-base-thread',
                              [ 'test-base-thread.c', '../pango/pango-base.c', '../pango/pango-base-thread.c' ],
                              dependencies: [ glib_dep, gobject_dep, threads_dep ],
                              include_directories: [ root_inc, pango_inc ],
                              c_args: common_cflags + test_cflags)
test('test-base-thread', test_base_thread,
     args: ['-k', '--tap'],
     env: test_env,
     suite: 'pango',
     protocol: 'tap')

# The object system is in libpango. The test uses its internal header, so
# it compiles the base layer and the object system into the test.
test_object = executable('test-object',
                         [ 'test-object.c', '../pango/pango-object.c', '../pango/pango-base.c',
                           '../pango/pango-base-thread.c' ],
                         dependencies: [ glib_dep, gobject_dep, threads_dep ],
                         include_directories: [ root_inc, pango_inc ],
                         c_args: common_cflags + test_cflags)
test('test-object', test_object,
     args: ['-k', '--tap'],
     env: test_env,
     suite: 'pango',
     protocol: 'tap')

test_env_de = environment()
test_env_de.set('srcdir', meson.current_source_dir())
test_env_de.set('G_TEST_SRCDIR', meson.current_source_dir())
test_env_de.set('G_TEST_BUILDDIR', meson.current_build_dir())
test_env_de.set('LC_ALL', 'de_DE.UTF-8')
test('test-base-de', test_base,
     args: ['-k', '--tap'],
     env: test_env_de,
     suite: 'pango',
     protocol: 'tap')

# Temporary (Phase 2.3 to Phase 11): compares pb_unichar_* with GLib.
# The pb_* functions are hidden in the library, so compile them in.
test_unicode_equiv = executable('test-unicode-equiv',
                                [ 'test-unicode-equiv.c', '../pango/pango-unicode.c' ],
                                dependencies: [ glib_dep, harfbuzz_dep ],
                                include_directories: [ root_inc, pango_inc ],
                                c_args: common_cflags + test_cflags)
test('test-unicode-equiv', test_unicode_equiv,
     args: ['-k', '--tap'],
     env: test_env,
     suite: 'pango',
     protocol: 'tap',
     timeout: 120)

foreach t: tests
  name = t[0]
  src = t.get(1, [ '@0@.c'.format(name) ])
  deps = t.get(2, [ libpango_dep ]) + [ glib_dep, gobject_dep, pango_test_dep ]

  bin = executable(name, src,
                   dependencies: deps,
                   include_directories: root_inc,
                   c_args: common_cflags + pango_debug_cflags + test_cflags,
                   cpp_args: common_cppflags + pango_debug_cflags + test_cflags)

  test(name, bin,
    args: ['-k', '--tap'],
    env: test_env,
    suite: 'pango',
    protocol: 'tap',
  )
endforeach

# Golden renders (Phase 0.4). Baseline PNGs live in tests/golden/<backend>/.
golden_inputs = meson.project_source_root() / 'utils'
golden_cflags = []
golden_backends = []
if host_system == 'darwin'
  golden_backends += 'coretext'
endif
if build_pangoft2
  golden_cflags += '-DGOLDEN_HAVE_FC'
  golden_backends += 'fc'
endif

golden_render = executable('golden-render', 'golden-render.c',
                           dependencies: [ libpangocairo_dep ] + (build_pangoft2 ? [ libpangoft2_dep ] : []),
                           include_directories: root_inc,
                           c_args: common_cflags + golden_cflags)

foreach backend : golden_backends
  test('golden-render-' + backend, find_program('python3'),
       args: [ files('golden-compare.py'), golden_render,
               backend, meson.current_source_dir() / 'fonts',
               meson.current_source_dir() / 'golden' / backend,
               golden_inputs ],
       env: test_env,
       suite: 'pango')
endforeach

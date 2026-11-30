rst2man = find_program('rst2man', 'rst2man.py', required: get_option('man-pages'))

rst_files = [
  [ 'pango-view', '1' ],
  [ 'pango-list', '1' ],
  [ 'pango-segmentation', '1' ],
]

rst2x_flags = [
  '--syntax-highlight=none',
]

if get_option('man-pages')

  foreach rst: rst_files
    man_name = rst[0]
    man_section = rst.get(1, '1')

    custom_target('man-@0@'.format(man_name),
      input: '@0@.rst'.format(man_name),
      output: '@0@.@1@'.format(man_name, man_section),
      command: [
        rst2man,
        rst2x_flags,
        '@INPUT@',
      ],
      capture: true,
      install: true,
      install_dir: get_option('mandir') / 'man@0@'.format(man_section),
      install_tag: 'doc',
    )
  endforeach
endif

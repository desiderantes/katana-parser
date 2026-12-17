project(
  'katana',
  'c',
  version: '1.2.0',
  license: 'MIT',
  meson_version: '>= 1.10.0',
  default_options: [
    'c_std=c23',
    'warning_level=1',
  ],
)

soversion = 1

fs = import('fs')

inc = include_directories('src')

katana_sources = files(
  'src/foundation.c',
  'src/match.c',
  'src/parser.c',
  'src/selector.c',
  'src/tokenizer.c',
)

if fs.exists('src/katana.tab.c') and fs.exists('src/katana.lex.c')
  katana_sources += files(
    'src/katana.tab.c',
    'src/katana.lex.c',
  )
else
  flex = find_program('flex')
  bison = find_program('bison')

  katana_tab = custom_target(
    'katana_tab',
    input: 'src/katana.y',
    output: ['katana.tab.c', 'katana.tab.h'],
    command: [bison, '--defines=@OUTPUT1@', '-o', '@OUTPUT0@', '@INPUT@'],
  )

  katana_lex = custom_target(
    'katana_lex',
    input: 'src/katana.l',
    output: ['katana.lex.c', 'katana.lex.h'],
    command: [flex, '--header-file=@OUTPUT1@', '-o', '@OUTPUT0@', '@INPUT@'],
  )

  katana_sources += [katana_tab, katana_lex]

  sh = find_program('sh')
  meson.add_dist_script(
    sh, '-c',
    'cd "$MESON_DIST_ROOT/src" && "$1" --defines=katana.tab.h -o katana.tab.c katana.y && "$2" --header-file=katana.lex.h -o katana.lex.c katana.l',
    '--', bison, flex,
  )
endif

katana_c_args = (host_machine.system() != 'windows' ? ['-D_POSIX_C_SOURCE=200809L'] : []) + ['-DKATANA_BUILDING']

is_subproj = meson.is_subproject()

libkatana = library(
  'katana',
  katana_sources,
  include_directories: inc,
  c_args: katana_c_args,
  gnu_symbol_visibility: 'hidden',
  version: meson.project_version(),
  soversion: soversion,
  install: not is_subproj,
)

katana_dep = declare_dependency(
  include_directories: inc,
  link_with: libkatana,
)
meson.override_dependency('katana', katana_dep)

if not is_subproj
  install_headers('src/katana.h')

  pkg = import('pkgconfig')
  pkg.generate(
    libkatana,
    name: 'Katana',
    description: 'A CSS parser in pure C.',
    filebase: 'katana',
  )

  executable('dump_stylesheet', 'examples/dump_stylesheet.c', dependencies: katana_dep)
  executable('fragment', 'examples/fragment.c', dependencies: katana_dep)

  test_katana = executable('test_katana', 'tests/test_katana.c', dependencies: katana_dep)
  test('katana', test_katana)

  executable('css_parsing_tests', 'tests/css_parsing_tests.c', dependencies: katana_dep)
  executable('bench_selectors', 'tests/bench_selectors.c', dependencies: katana_dep)
endif

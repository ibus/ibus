ibus_bin_sources = files(
  'main.vala',
  'krcfile.vala',
)

ibus_bin_deps = [
  glib_dep,
  gio_dep,
  gobject_dep,
  ibus_dep,
  ibus_vapi,
  posix_dep,
  config_vapi,
  dbus_vapi,
]

ibus_bin_cflags = [
  '-DGETTEXT_PACKAGE="@0@"'.format(gettext_package),
  '-DIBUS_COMPILATION',
]

ibus_bin_valaflags = [
]

if get_option('emoji-dict') and get_option('ui')
  ibus_bin_valaflags += [ '-D', 'EMOJI_DICT' ]
endif

if enable_xim
  ibus_bin_valaflags += [ '-D', 'ENABLE_XIM' ]
  ibus_bin_deps += [ x11_dep ]
endif

if enable_wayland
  ibus_bin_valaflags += [ '-D', 'ENABLE_WAYLAND' ]
  ibus_bin_deps += [ wayland_dep ]
endif

if enable_introspection
  libibusimmodule_sources = [
    'ibusimmodule.c',
  ]
  libibusimmodule_headers = [
    'ibusimmodule.h',
  ]
  libibusimmodule_cflags = [
    '-DGTK2_IM_MODULEDIR="@0@"'.format(gtk2_im_module_dir),
    '-DGTK3_IM_MODULEDIR="@0@"'.format(gtk3_im_module_dir),
    '-DGTK4_IM_MODULEDIR="@0@"'.format(gtk4_im_module_dir),
  ]
  libibusimmodule_deps = [
    glib_dep,
  ]

  libibusimmodule = static_library('libibusimmodule',
    files(libibusimmodule_sources),
    include_directories: [ config_h_inc, ],
    c_args: libibusimmodule_cflags,
    dependencies: libibusimmodule_deps,
  )

  libibusimmodule_dep = declare_dependency(
    link_with: libibusimmodule,
    include_directories: [ config_h_inc, ],
    sources: files(libibusimmodule_headers),
  )

  ibusimmodule_gir = gnome.generate_gir(libibusimmodule,
    sources: files(libibusimmodule_headers),
    namespace: 'IBusIMModule',
    nsversion: ibus_api_version,
    identifier_prefix: 'IBus',
    symbol_prefix: [
      'ibus',
    ],
    header: libibusimmodule_headers,
    includes: [ 'GLib-2.0', ],
    extra_args: ibus_lib_cflags + introspection_args,
  )

   ibusimmodule_vapi = gnome.generate_vapi('ibus-immodule-1.0',
    sources: [
      ibusimmodule_gir.get(0),
    ],
    packages: [ 'gio-2.0', ],
    metadata_dirs: [ '.' ],
    vapi_dirs: [ '.' ],
  )

  ibus_bin_deps += [ ibusimmodule_vapi, libibusimmodule_dep ]
endif

ibus_bin = executable('ibus',
  ibus_bin_sources,
  dependencies: ibus_bin_deps,
  c_args: ibus_bin_cflags,
  vala_args: ibus_bin_valaflags,
  install: true,
)

# manpage
configure_file(
  input: 'ibus.1.in',
  output: '@BASENAME@',
  configuration: {
    'VERSION': meson.project_version(),
  },
  install: true,
  install_dir: get_option('mandir') / 'man1',
)

# bash completion
install_data('ibus.bash',
  install_dir: get_option('datadir') / 'bash-completion' / 'completions',
)


if get_option('tests')
  tools_tests = []

  bin_tests_cflags = [
    '-DIBUS_LIBDIR="@0@"'.format(get_option('prefix') / get_option('libdir')),
    '-DIBUS_TEST_BUILD',
  ]

  if enable_gtk4 or enable_gtk3
    tools_tests += {
      'name': 'bintest',
      'extra_sources': libibusimmodule_sources,
      'extra_deps': libibusimmodule_deps,
      'dependencies': [ 'display' ],
    }
  endif

  foreach _test : tools_tests
    test_bin = executable(_test['name'],
      files(['@0@.c'.format(_test['name'])] + _test.get('extra_sources', [])),
      dependencies: ibus_tests_deps + _test.get('extra_deps', []),
      c_args: bin_tests_cflags + libibusimmodule_cflags + ibus_tests_cflags,
      include_directories: config_h_inc,
      install: false,
    )

    timeout = _test.get('timeout', 30)

    test(_test['name'], ibus_tests_runner,
      args: [ test_bin, meson.current_source_dir() ],
      env: environment(ibus_tests_env),
      suite: [ 'tools' ] + _test.get('dependencies', []),
      protocol: 'tap',
      timeout: timeout,
      is_parallel: false,
    )
  endforeach
endif

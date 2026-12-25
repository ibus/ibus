ibus_sources = files(
  'ibusaccelgroup.c',
  'ibusattribute.c',
  'ibusattrlist.c',
  'ibusbus.c',
  'ibuscomponent.c',
  'ibusconfig.c',
  'ibusconfigservice.c',
  'ibusemoji.c',
  'ibusengine.c',
  'ibusenginedesc.c',
  'ibusenginesimple.c',
  'ibuserror.c',
  'ibusfactory.c',
  'ibushotkey.c',
  'ibusinputcontext.c',
  'ibuskeymap.c',
  'ibuskeys.c',
  'ibuskeyuni.c',
  'ibuslookuptable.c',
  'ibusmessage.c',
  'ibusobject.c',
  'ibusobservedpath.c',
  'ibuspanelservice.c',
  'ibusproperty.c',
  'ibusproplist.c',
  'ibusproxy.c',
  'ibusregistry.c',
  'ibusserializable.c',
  'ibusservice.c',
  'ibusshare.c',
  'ibustext.c',
  'ibusunicode.c',
  'ibusutil.c',
  'ibusxevent.c',
  'ibusxml.c',
)

ibus_headers = files(
  'ibus-visibility.h',
  'ibus.h',
  'ibusaccelgroup.h',
  'ibusattribute.h',
  'ibusattrlist.h',
  'ibusbus.h',
  'ibuscomponent.h',
  'ibusconfig.h',
  'ibusconfigservice.h',
  'ibusdebug.h',
  'ibusemoji.h',
  'ibusengine.h',
  'ibusenginedesc.h',
  'ibusenginesimple.h',
  'ibuserror.h',
  'ibusfactory.h',
  'ibushotkey.h',
  'ibusinputcontext.h',
  'ibuskeymap.h',
  'ibuskeys.h',
  'ibuskeysyms-compat.h',
  'ibuskeysyms.h',
  'ibuslookuptable.h',
  'ibusmessage.h',
  'ibusobject.h',
  'ibusobservedpath.h',
  'ibuspanelservice.h',
  'ibusproperty.h',
  'ibusproplist.h',
  'ibusproxy.h',
  'ibusregistry.h',
  'ibusserializable.h',
  'ibusservice.h',
  'ibusshare.h',
  'ibustext.h',
  'ibustypes.h',
  'ibusunicode.h',
  'ibusutil.h',
  'ibusxevent.h',
  'ibusxml.h',
)

ibus_version_h = configure_file(
  input: 'ibusversion.h.in',
  output: '@BASENAME@',
  configuration: {
    'IBUS_MAJOR_VERSION': ibus_major_version,
    'IBUS_MINOR_VERSION': ibus_minor_version,
    'IBUS_MICRO_VERSION': ibus_micro_version,
  },
)
install_headers(ibus_headers, ibus_version_h,
  subdir: package_string,
)

ibus_marshalers = gnome.genmarshal('ibusmarshalers',
  prefix: '_ibus_marshal',
  sources: 'ibusmarshalers.list',
)

ibus_enums = gnome.mkenums('ibusenumtypes',
  sources: ibus_headers,
  identifier_prefix: 'IBus',
  c_template: 'ibusenumtypes.c.template',
  h_template: 'ibusenumtypes.h.template',
  install_header: true,
  install_dir: get_option('includedir') / package_string,
)

ibus_gresources_xml = configure_file(
  input: 'ibus.gresources.xml.in',
  output: '@BASENAME@',
  configuration: {
    'ENDIAN': endian,
  },
)

gen_internal_compose_table_sources = files([
  'gencomposetable.c',
  'ibuscomposetable.c',
  'ibuserror.c',
  'ibuskeys.c',
  'ibuskeyuni.c',
])

ibus_deps = [
  glib_dep,
  gobject_dep,
  gio_dep,
  gio_unix_dep,
]

ibus_lib_cflags = [
  '-DG_LOG_DOMAIN="@0@"'.format(ibus_log_domain),
  '-DIBUS_CACHE_DIR="@0@"'.format(get_option('localstatedir') / 'cache' / 'ibus'),
  '-DIBUS_DATA_DIR="@0@"'.format(pkgdatadir),
  '-DIBUS_DISABLE_DEPRECATION_WARNINGS',
  '-DIBUS_COMPILATION',
  '-DISOCODES_PREFIX="@0@"'.format(isocodes_prefix),
  '-DX11_LOCALEDATADIR="@0@"'.format(x11_localedatadir),
]

ibus_symbolmap = meson.current_source_dir() / 'libibus.map'
ibus_linkflags = cc.get_supported_link_arguments(
  '-Wl,--version-script,@0@'.format(ibus_symbolmap),
)

# The tools below generate data files during the build.
if use_native_tools
  ibus_tools_deps = [
    dependency('glib-2.0', version: '>=' + min_glib_version, native: true),
    dependency('gobject-2.0', version: '>=' + min_glib_version, native: true),
    dependency('gio-2.0', version: '>=' + min_glib_version, native: true),
    dependency('gio-unix-2.0', version: '>=' + min_glib_version, native: true),
  ]
  # add_project_arguments() in the top directory is for the host machine only.
  ibus_tools_cflags = ibus_lib_cflags + [ '-DHAVE_CONFIG_H' ]
else
  ibus_tools_deps = ibus_deps
  ibus_tools_cflags = ibus_lib_cflags
endif

gen_internal_compose_table = executable('gen-internal-compose-table',
  sources: gen_internal_compose_table_sources,
  c_args: ibus_tools_cflags,
  include_directories: config_h_inc,
  dependencies: ibus_tools_deps,
  native: use_native_tools,
)

subdir('compose')

ibusresources = gnome.compile_resources('ibusresources',
  ibus_gresources_xml,
  dependencies: ibus_gresources_data_gen,
  source_dir: [
      # List in order of preference
      meson.current_build_dir(),
      meson.current_source_dir(),
  ],
  c_name: '_ibus',
  extra_args: '--manual-register',
)

libibus = library('ibus-@0@'.format(ibus_api_version),
  [
    ibus_sources,
    ibus_version_h,
    ibus_marshalers,
    ibus_enums,
    ibusresources,
    files('ibuscomposetable.c'),
  ],
  dependencies: ibus_deps,
  c_args: ibus_lib_cflags,
  link_args: ibus_linkflags,
  include_directories: config_h_inc,
  version: ibus_abi_version,
  install: true,
)

# Easy-to-reuse dependency
ibus_dep = declare_dependency(
  link_with: libibus,
  sources: [
    ibus_enums[1],
    ibus_marshalers[1],
  ],
  include_directories: include_directories('.'),
)

# The emoji and Unicode parsers use the libibus API.
if use_native_tools and (get_option('emoji-dict') or get_option('unicode-dict'))
  libibus_native = static_library('ibus-native',
    [
      ibus_sources,
      ibus_version_h,
      ibus_marshalers,
      ibus_enums,
      ibusresources,
      files('ibuscomposetable.c'),
    ],
    dependencies: ibus_tools_deps,
    c_args: ibus_tools_cflags,
    include_directories: config_h_inc,
    native: true,
  )
  ibus_parser_dep = declare_dependency(
    link_with: libibus_native,
    sources: [
      ibus_enums[1],
      ibus_marshalers[1],
    ],
    dependencies: ibus_tools_deps,
    include_directories: include_directories('.'),
  )
else
  ibus_parser_dep = ibus_dep
endif

# pkgconfig
pkgconfig.generate(libibus,
  filebase: 'ibus-@0@'.format(ibus_api_version),
  name: 'IBus',
  description: 'IBus Library',
  requires: [ 'gobject-2.0', 'gio-2.0' ],
  subdirs: 'ibus-@0@'.format(ibus_api_version),
  variables: [
    'exec_prefix=${prefix}',
    'datadir=${prefix}/share',
    'pkgdatadir=${prefix}/share/ibus',
  ],
)

# GObject Introspection (GIR) file
if enable_introspection
  ibus_gir_args = ibus_lib_cflags + introspection_args
  if not introspection_dep.version().version_compare('>=0.9.6')
    ibus_gir_args += [ '--strip-prefix=IBus', ]
  endif
  ibus_gir = gnome.generate_gir(libibus,
    sources: [
      ibus_headers,
      ibus_sources,
      ibus_enums,
      ibus_version_h,
    ],
    namespace: 'IBus',
    nsversion: ibus_api_version,
    identifier_prefix: 'IBus',
    symbol_prefix: [
      'ibus',
    ],
    header: 'ibus.h',
    includes: [ 'GLib-2.0', 'GObject-2.0', 'Gio-2.0', ],
    extra_args: ibus_gir_args,
    export_packages: 'ibus-1.0',
    install: true,
  )
endif

check_size = '''
import os, sys
from pathlib import Path
destdir_prefix = os.getenv('MESON_INSTALL_DESTDIR_PREFIX')
prefix = os.getenv('MESON_INSTALL_PREFIX')
if destdir_prefix == None:
  print('Cannot get destdir')
  sys.exit(0)
if len(sys.argv) < 2:
  print(f'Usage {sys.argv[0]} dictpath')
  sys.exit(1)
arg1 = sys.argv[1]
if prefix != None and arg1.startswith(prefix):
  arg1 = arg1[len(prefix):]
while arg1[0] == '/':
  arg1 = arg1[1:]
dictdir = Path(destdir_prefix) / arg1
print(f'Checking null dict files in {str(dictdir)}')
if not dictdir.exists():
  sys.exit(0)
for dict in list(dictdir.glob('**/*.dict')):
  if dict.stat().st_size == 0:
    print(f'Deleting a null dict {str(dict)}')
    dict.unlink()
'''

if get_option('emoji-dict')
  emoji_parser_deps = [
    ibus_tools_deps,
    ibus_parser_dep,
  ]

  if json_glib_dep.found()
    emoji_parser_deps += json_glib_dep
  endif

  emoji_parser = executable('emoji-parser',
    'emoji-parser.c',
    dependencies: emoji_parser_deps,
    c_args: ibus_tools_cflags,
    include_directories: config_h_inc,
    native: use_native_tools,
  )

  emoji_langs = run_command(
    find_program('get_system_langs.py'),
    emoji_annotation_dir,
    check: true,
  ).stdout().split('\n')
  message('Found emoji annotations for @0@'.format(emoji_langs))

  foreach lang : emoji_langs
    gen_emoji_dict = 'emoji-@0@.dict'.format(lang)
    emoji_parser_extra_opts = []

    emoji_xml = emoji_annotation_dir / lang + '.xml'
    derived_xml = emoji_annotation_dir / '..' / 'annotationsDerived' / lang + '.xml'
    if fs.is_file(derived_xml)
      emoji_parser_extra_opts += [ '--xml-derived', derived_xml ]
    endif

    if lang == 'en'
      emoji_parser_extra_opts += [
        '--xml-ascii', files(source_root / 'data' / 'annotations' / 'en_ascii.xml'),
        '--out-category', 'ibusemojigen.h',
      ]
    endif

    if fs.exists(meson.current_build_dir() / gen_emoji_dict)
      install_data(
        meson.current_build_dir() / gen_emoji_dict,
        install_dir: pkgdatadir / 'dicts',
      )
    else
      emoji_parser_gen = custom_target(gen_emoji_dict,
        input: emoji_xml,
        output: gen_emoji_dict,
        command: [
          emoji_parser,
          '--unicode-emoji-dir', get_option('unicode-emoji-dir'),
          '--xml', emoji_xml,
          '--out', '@OUTPUT@',
          emoji_parser_extra_opts,
        ],
        install_dir: pkgdatadir / 'dicts',
        # The conditional installation does not work so use
        # meson.add_install_script()
        # install: fs.exists('@OUTPUT@') and fs.size('@OUTPUT@') > 0,
        install: true,
        build_by_default: true,
      )
    endif
  endforeach

  # There are cases where there was no .dict file to output
  # so don't try to install them (or Meson complains)
  meson.add_install_script(python.full_path(),
    '-c', check_size, pkgdatadir / 'dicts')
endif

if get_option('unicode-dict')
  unicode_parser_deps = [
    ibus_tools_deps,
    ibus_parser_dep,
  ]

  unicode_parser = executable('unicode-parser',
    'unicode-parser.c',
    dependencies: unicode_parser_deps,
    c_args: ibus_tools_cflags,
    include_directories: config_h_inc,
    native: use_native_tools,
  )

  unicode_names_dict = custom_target('unicode-names.dict',
    input: get_option('ucd-dir') / 'NamesList.txt',
    output: 'unicode-names.dict',
    command: [
      unicode_parser,
      '--input-names-list', '@INPUT@',
      '--output-names-list', '@OUTPUT@',
    ],
    build_by_default: true,
    install: true,
    install_dir: pkgdatadir / 'dicts',
  )

  unicode_blocks_dict = custom_target('unicode-blocks.dict',
    input: get_option('ucd-dir') / 'Blocks.txt',
    output: 'unicode-blocks.dict',
    command: [
      unicode_parser,
      '--input-blocks', '@INPUT@',
      '--output-blocks-trans', 'ibusunicodegen.h',
      '--output-blocks', '@OUTPUT@',
    ],
    build_by_default: true,
    install: true,
    install_dir: pkgdatadir / 'dicts',
  )
endif

# Tests
if get_option('tests')
  subdir('tests')
endif

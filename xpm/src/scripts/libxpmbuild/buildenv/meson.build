libxpmbuild_module = 'buildenv'

sources = [
  'buildflags.sh.in',
  'compiler.sh.in',
  'debugflags.sh.in',
  'fortran.sh.in',
  'lto.sh.in',
  'makeflags.sh.in',
  'rust.sh.in',
]

foreach src : sources
  output_dir = join_paths(get_option('datadir'), 'xpm-build', libxpmbuild_module)

  custom_target(
    libxpmbuild_module + '_' + src.underscorify(),
    command : [ SCRIPT_EDITOR, '@INPUT@', '@OUTPUT@' ],
    input : src,
    output : '@BASENAME@',
    install : true,
    install_dir : output_dir)
endforeach

libxpmbuild_module = 'lint_package'

sources = [
  'build_references.sh.in',
  'dotfiles.sh.in',
  'file_names.sh.in',
  'missing_backup.sh.in',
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

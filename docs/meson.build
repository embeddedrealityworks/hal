asciidoctor = find_program('asciidoctor', required: false)
mrdocs = find_program('mrdocs', required: false)

if asciidoctor.found()
  adoc_files = files('index.adoc')

  adoc_target = custom_target(
    'adocs',
    command: [
      asciidoctor,
      '-b',
      'html5',
      '-d',
      'book',
      '--failure-level',
      'ERROR',
      '-r',
      'asciidoctor-diagram',
      '-a',
      'release-version=@0@'.format(meson.project_version()),
      '@INPUT@',
      '-D',
      '@OUTPUT@',
      ],
    input: adoc_files,
    output: 'manual',
    )
else
  message('asciidoctor not found, skipping documentation build')
endif

if mrdocs.found()
  mrdocs_config = files('mrdocs.yml')

  mrdocs_target = custom_target(
    'mrdocs',
    command: [
      mrdocs,
      '--config=@0@'.format(mrdocs_config.get(0).full_path()),
      '--compilation-database=@0@'.format(meson.project_build_root() / 'compile_commands.json'),
      '--output=@0@'.format(meson.current_build_dir() / 'manual'),
      ],
    output: 'api'
    )
else
  message('mrdocs not found, skipping api documentation build')
endif

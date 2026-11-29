doxygen = find_program('doxygen', required: false)
dot = find_program('dot', required: false)
asciidoc = find_program('asciidoctor', required: false)

alldocs = []

if doxygen.found()
    src = meson.project_source_root()
    doxy_input = [src / 'include', src / 'README.md']

    cdata = configuration_data()
    cdata.set('PROJECT_NAME', meson.project_name())
    cdata.set('PROJECT_VERSION', meson.project_version())
    cdata.set('PROJECT_BRIEF', 'Portable HAL')
    cdata.set('PROJECT_BUNDLE_ID', 'com.embeddedrealityworks.hal')
    cdata.set('PROJECT_PUBLISHER_ID', 'com.embeddedrealityworks')
    cdata.set('PROJECT_INPUT', ' '.join(doxy_input))
    cdata.set('PROJECT_MAINPAGE', src / 'README.md')
    cdata.set('PROJECT_OUTPUT', meson.current_build_dir())
    if dot.found()
        cdata.set('PROJECT_HAVE_DOT', 'YES')
        cdata.set('PROJECT_DOT_PATH', dot.full_path())
    else
        cdata.set('PROJECT_HAVE_DOT', 'NO')
        cdata.set('PROJECT_DOT_PATH', '')
    endif

    doxyfile = configure_file(
        input: 'Doxyfile.in',
        output: 'Doxyfile',
        configuration: cdata,
        install: false,
    )

    alldocs += custom_target(
        'api-generated',
        output: 'html',
        command: [doxygen, doxyfile],
        build_always_stale: true,
        build_by_default: false,
    )

else
    message('Doxygen not found, skipping API documentation generation.')
endif

if asciidoc.found()
    docs = files('index.adoc')
    alldocs += custom_target(
        'adocs',
        input: docs,
        output: 'manual',
        command: [
            asciidoc,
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
    )
else
    message('Asciidoctor not found, skipping manual generation.')
endif

run_target('docs', command: ['echo', 'Built documentation'], depends: alldocs)

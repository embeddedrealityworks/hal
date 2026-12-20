asciidoctor = find_program('asciidoctor', required: false)
mrdocs = find_program('mrdocs', required: false)

if mrdocs.found()
    mrdocs_config = files('mrdocs.yml')

    mrdocs_target = custom_target(
        'mrdocs',
        command: [
            mrdocs,
            '--config=@0@'.format(mrdocs_config.get(0).full_path()),
            '--compilation-database=@0@'.format(
                meson.project_build_root() / 'compile_commands.json',
            ),
            '--output=@0@'.format(meson.current_build_dir() / 'api'),
        ],
        output: 'api',
        # It finds the headers itself, so ninja cannot tell when they change.
        build_always_stale: true,
    )
else
    message('mrdocs not found, skipping api documentation build')
endif

if asciidoctor.found()
    # The manual links to the reference when there is one.
    api_args = []
    api_deps = []
    if mrdocs.found()
        api_target = custom_target(
            'reference',
            command: [
                asciidoctor,
                '-b',
                'html5',
                '--failure-level',
                'ERROR',
                '-a',
                'source-highlighter=rouge',
                '-a',
                'toc=left',
                '-R',
                '@INPUT@',
                '-D',
                '@OUTPUT@',
                # asciidoctor expands the pattern.
                '@INPUT@/**/*.adoc',
            ],
            input: mrdocs_target,
            output: 'reference',
            # Rewriting files inside api/ does not change the directory's timestamp.
            build_always_stale: true,
        )
        api_args = ['-a', 'api=../reference']
        api_deps = [api_target]
    endif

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
            api_args,
            '@INPUT@',
            '-D',
            '@OUTPUT@',
        ],
        input: adoc_files,
        depends: api_deps,
        depend_files: files(
            'api.adoc',
            'dependencies.adoc',
            'design.adoc',
            'intro.adoc',
            'status.adoc',
            'style.adoc',
            'toolchains.adoc',
        ),
        output: 'manual',
    )
else
    message('asciidoctor not found, skipping documentation build')
endif

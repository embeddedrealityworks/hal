ut_dep = subproject('ut').get_variable('boostut_dep')

foreach name : ['gpio']
    test(
        name,
        executable(
            name + '_test',
            name + '_test.cpp',
            dependencies: [hal_dep, ut_dep],
            # conc is set up freestanding for the target, which hides the <mutex> policy the host needs.
            cpp_args: ['-USIMULATE_FREESTANDING'] + meson.get_compiler('cpp').get_supported_arguments(
                # GCC: groov::test's bus list (stdx::type_map) has a lambda base.
                '-Wno-subobject-linkage',
            ),
        ),
    )
endforeach

# shortcut: host tests need a native build dir. In a cross build they would need
# subproject(..., native: true), which Meson 1.12.1 breaks when a subproject is
# reached twice ("Second call to project()"; mp11, stdx, conc are); retry on newer Meson.
ut_dep = subproject('ut').get_variable('boostut_dep')

foreach name : ['bus', 'convert', 'gpio', 'interfaces', 'log', 'serial', 'time']
    test(
        name,
        executable(
            name + '_test',
            name + '_test.cpp',
            dependencies: [hal_dep, ut_dep],
            cpp_args: meson.get_compiler('cpp').get_supported_arguments(
                # GCC: groov::test's bus list (stdx::type_map) has a lambda base.
                '-Wno-subobject-linkage',
            ),
        ),
    )
endforeach

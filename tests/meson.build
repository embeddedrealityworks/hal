ut_dep = subproject('ut').get_variable('boostut_dep')

foreach name : []
    test(
        name,
        executable(
            name + '_test',
            name + '_test.cpp',
            dependencies: [hal_dep, ut_dep],
        ),
    )
endforeach

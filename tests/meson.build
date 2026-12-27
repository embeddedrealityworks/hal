ut_dep = subproject('ut').get_variable('boostut_dep')

foreach name : ['gpio', 'headers', 'i2c', 'lin', 'log', 'sender', 'serial', 'spi', 'time', 'usage']
    test(
        name,
        executable(
            name + '_test',
            name + '_test.cpp',
            # A bare-metal build sets this for the dependencies, but tests run natively.
            cpp_args: '-USIMULATE_FREESTANDING',
            dependencies: [hal_dep, ut_dep],
            native: true,
        ),
    )
endforeach

# In a cross build, also compile every header and a log line for the target.
if meson.is_cross_build()
    static_library(
        'embedded',
        'embedded.cpp',
        cpp_args: '-Wno-unused-template',
        dependencies: hal_dep,
        # LTO would put off generating code until a link that never happens.
        override_options: ['b_lto=false'],
    )
endif

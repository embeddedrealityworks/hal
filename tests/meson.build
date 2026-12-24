ut_dep = subproject('ut').get_variable('boostut_dep')

foreach name : ['gpio', 'headers', 'i2c', 'log', 'sender', 'serial', 'spi', 'time']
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

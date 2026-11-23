test('ioc_parse', python3, args: files('ioc_parse_test.py'))

if not add_languages('cpp', native: true, required: false)
  subdir_done()
endif

ut_dep = subproject('ut').get_variable('boostut_dep')
native_args = [
  # The deps are set up for the target.
  '-USIMULATE_FREESTANDING',
  '-U_GLIBCXX_ASSERTIONS',
  '-Wno-missing-braces',
] + meson.get_compiler('cpp', native: true).get_supported_arguments('-Wno-subobject-linkage')
native_options = ['b_lto=false', 'cpp_std=c++23', 'cpp_eh=default', 'cpp_rtti=true']

# Chip drivers over fake buses, with include/ only: they build on no platform,
# which keeps include/hal free of vendor headers.
foreach name : ['bme280', 'mcp23017']
  test(name, executable(name + '_test', 'host' / name + '_test.cpp',
    include_directories: hal_inc,
    dependencies: [groov_dep, ut_dep, mpunits_dep],
    cpp_args: native_args,
    override_options: native_options,
    native: true,
  ))
endforeach

# stm32 platform on mock registers: the configured part's headers, and the
# mock bus (host/mock.hpp, force-included before every groov header). The init
# checks expect the clocks of tests/data/*.ini; other clocks fail them.
if get_option('platform') != 'stm32'
  subdir_done()
endif

instances = stm32_sub.get_variable('part')['instances'].split(',')
host_tests = {
  'gpio': [],
  'usart': ['usart2'],
  'i2c': ['i2c1'],
  'spi': ['spi1'],
  'can': ['can1'],
}

foreach name, needs : host_tests
  need_ok = true
  foreach n : needs
    need_ok = need_ok and n in instances
  endforeach
  if need_ok
    test(name, executable(name + '_test', 'host' / name + '_test.cpp',
      include_directories: [hal_inc, include_directories('../include/platform/stm32'),
                            stm32_sub.get_variable('inc')],
      dependencies: [groov_dep, ut_dep, mpunits_dep],
      cpp_args: native_args + ['-include', meson.current_source_dir() / 'host' / 'mock.hpp'],
      override_options: native_options,
      native: true,
    ))
  endif
endforeach

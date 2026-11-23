project('hal', ['cpp'],
  version: '0.1.0',
  default_options: [
    'cpp_std=c++23',
    'default_library=static',
    'b_lto=true',
    'cpp_eh=none',
    'cpp_rtti=false',
    'optimization=s',
    'warning_level=3',
    'debug=false',
    'strip=true',
    ],
  meson_version: '>=1.12',
  )

fs = import('fs')
python3 = import('python').find_installation('python3')

# dependencies

cib_sub = subproject('compile-time-init-build')
cib_dep = cib_sub.get_variable('cib_dep')

groov_dep = subproject('generic-register-operation-optimizer').get_variable('groov_dep')

mpunits_sub = subproject('mp-units', default_options: {'mp_units_api_freestanding': true})
mpunits_dep = mpunits_sub.get_variable('mp_dep')

# include/hal: interfaces, chip drivers and register buses, independent of the
# MCU vendor. platform/<name>: that vendor's implementations, behind
# <hal/platform/...>.
hal_inc = include_directories('include')
hal_core_dep = declare_dependency(
  include_directories: hal_inc,
  dependencies: [groov_dep, mpunits_dep],
  )

subdir('include' / 'platform' / get_option('platform'))

hal_dep = declare_dependency(dependencies: [hal_core_dep, platform_dep, cib_dep])

if get_option('tests')
  subdir('tests')
  subdir('examples')
endif

if get_option('docs')
  subdir('docs')
endif

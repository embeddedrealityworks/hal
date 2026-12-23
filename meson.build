project(
    'hal',
    ['cpp'],
    version: '0.1.0',
    default_options: [
        'b_lto=true',
        'build.cpp_eh=none',
        'build.cpp_rtti=false',
        'build.cpp_std=c++23',
        'cpp_eh=none',
        'cpp_rtti=false',
        'cpp_std=c++23',
        'default_library=static',
        'optimization=s',
        'warning_level=3',
        'werror=true',
    ],
    meson_version: '>=1.12',
)

mpunits_dep = subproject(
    'mp-units',
    default_options: ['mp_units_api_freestanding=true'],
).get_variable(
    'mp_dep',
)

cib_dep = subproject('compile-time-init-build').get_variable('cib_dep')

hal_inc = include_directories('include')
hal_dep = declare_dependency(
    include_directories: hal_inc,
    dependencies: [mpunits_dep, cib_dep],
)

if not meson.is_subproject()
    if get_option('tests')
        subdir('tests')
    endif
    if get_option('docs')
        subdir('docs')
    endif
endif

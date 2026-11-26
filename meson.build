project(
    'hal',
    ['cpp'],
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

# include/hal uses explicit object parameters (C++23 `this auto&& self`).
cpp = meson.get_compiler('cpp')
if cpp.get_id() == 'gcc' and cpp.version().version_compare('<14')
    error('hal needs GCC 14 or later (explicit object parameters), found GCC', cpp.version())
endif

# dependencies

cib_sub = subproject('compile-time-init-build')
cib_dep = cib_sub.get_variable('cib_dep')

groov_sub = subproject('generic-register-operation-optimizer')
groov_dep = groov_sub.get_variable('groov_dep')

mpunits_sub = subproject(
    'mp-units',
    default_options: {'mp_units_api_freestanding': true},
)
mpunits_dep = mpunits_sub.get_variable('mp_dep')

hal_inc = include_directories('include')
# shortcut: cib's log/log.hpp declares static function templates, so Clang
# warns -Wunused-template in every TU that logs; drop this once upstream fixes it.
hal_dep = declare_dependency(
    include_directories: hal_inc,
    compile_args: cpp.get_supported_arguments('-Wno-unused-template'),
    dependencies: [cib_dep, groov_dep, mpunits_dep],
)

if not meson.is_subproject()
    if get_option('tests') and not meson.is_cross_build()
        subdir('tests')
    endif

    if get_option('docs')
        subdir('docs')
    endif
endif

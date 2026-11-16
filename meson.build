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

# read project configuration from .ioc file
fs = import('fs')
python3 = import('python').find_installation('python3')
ioc_parse = meson.current_source_dir() / 'scripts' / 'ioc_parse.py'

ioc_file = get_option('ioc')
if not fs.is_absolute(ioc_file)
  error('The path to the .ioc file must be absolute. :', + ioc_file)
endif
if not fs.is_file(ioc_file)
  error('The .ioc file does not exists. :', ioc_file)
endif

ioc = {}
ioc_kv = run_command(python3, ioc_parse, ioc_file, check: true)
foreach line : ioc_kv.stdout().split('\n')
  if line != ''
    kv = line.split('=')
    ioc += {kv[0]: '='.join(kv.slice(1, kv.length()))}
  endif
endforeach
ioc = {}
ioc_conf = configuration_data(ioc)

# dependencies

cib_sub = subproject('compile-time-init-build')
cib_dep = cib_sub.get_variable('cib_dep')

stm32_sub = subproject('stm32')
stm32_dep = stm32_sub.get_variable('stm32_dep')

mpunits_sub = subproject('mpunits')
mpunits_dep = mpunits_sub.get_variable('mpunits_dep')

hal_inc = include_directories('include')
hal_dep = declare_dependency(
  include_directories: hal_inc,
  dependencies: [cib_dep, stm32_dep, mpunits_dep],
  )

if get_option('tests')
  subdir('tests')
endif

if get_option('docs')
  subdir('docs')
endif

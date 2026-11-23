# The stm32 platform: register definitions from the stm32 subproject, part,
# peripherals and clocks from a .ioc or a machine file.
ioc_parse = meson.project_source_root() / 'scripts' / 'ioc-parse.py'

# Empty: the stm32 options come from a machine file ([stm32:project options]).
ioc = {}
ioc_file = get_option('ioc')
if ioc_file != ''
  if not fs.is_absolute(ioc_file)
    error('The path to the .ioc file must be absolute:', ioc_file)
  endif
  if not fs.is_file(ioc_file)
    error('The .ioc file does not exist:', ioc_file)
  endif
  ioc_kv = run_command(python3, ioc_parse, ioc_file, check: false)
  if ioc_kv.returncode() != 0
    error(ioc_kv.stderr().strip())
  endif
  foreach line : ioc_kv.stdout().split('\n')
    if line != ''
      kv = line.split('=')
      key = kv[0]
      value = '='.join(kv.slice(1, kv.length()))
      if key == 'peripherals'
        ioc += {key: value == '' ? [] : value.split(',')}
      elif value.to_lower() == value and value.strip('0123456789') == ''
        ioc += {key: value.to_int()}
      else
        ioc += {key: value}
      endif
    endif
  endforeach
  # Reconfigure when the .ioc changes.
  fs.read(ioc_file)
endif

stm32_sub = subproject('stm32', default_options: {'build-tests': false} + ioc)
stm32_dep = stm32_sub.get_variable('stm32_dep')

platform_dep = declare_dependency(
  include_directories: include_directories('.'),
  dependencies: stm32_dep,
  )

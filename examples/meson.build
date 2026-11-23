# The examples use stm32 instance names and pins.
if get_option('platform') != 'stm32'
  subdir_done()
endif

# Target programs, also a check that the HAL builds with the cross toolchain.
objcopy = find_program('objcopy')
instances = stm32_sub.get_variable('part')['instances'].split(',')

examples = {
  'blinky': ['usart2'],
  'bme280': ['usart2', 'i2c1'],
  'mcp23017': ['i2c1'],
  'can_loopback': ['can1'],
}

foreach name, needs : examples
  need_ok = true
  foreach n : needs
    need_ok = need_ok and n in instances
  endforeach
  if need_ok
    exe = executable(name, name + '.cpp', dependencies: hal_dep, name_suffix: 'elf')
    custom_target(name + '.bin',
      input: exe,
      output: name + '.bin',
      command: [objcopy, '-O', 'binary', '@INPUT@', '@OUTPUT@'],
      build_by_default: true,
    )
  endif
endforeach

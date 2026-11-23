#!/usr/bin/env python3
"""Self-check for scripts/ioc-parse.py against the sample .ioc files."""
import importlib.util
import sys
from pathlib import Path

sys.dont_write_bytecode = True  # no __pycache__ in scripts/

ROOT = Path(__file__).resolve().parent.parent
spec = importlib.util.spec_from_file_location("ioc_parse", ROOT / "scripts" / "ioc-parse.py")
ioc = importlib.util.module_from_spec(spec)
spec.loader.exec_module(ioc)
data = ROOT / "tests" / "data"

f411 = ioc.parse((data / "nucleo-f411re.ioc").read_text())
assert f411 == {
    "mcu": "STM32F411RETx", "peripherals": "i2c1,spi1,usart2",
    "sysclk_source": "pll", "pll_source": "hsi",
    "pll_n": "336", "pll_p": "4", "apb1_div": "2",
}, f411

f103 = ioc.parse((data / "nucleo-f103rb.ioc").read_text())
assert f103 == {
    "mcu": "STM32F103RBTx", "peripherals": "afio,can1,i2c1,spi1,usart2",
    "sysclk_source": "pll", "pll_source": "hse", "pll_n": "9",
    "apb1_div": "2", "hse_hz": "8000000", "hse_mode": "bypass",
}, f103

assert ioc.number("x", "RCC_HSE_PREDIV_DIV2") == 2
for bad in ("RCC_PLL_MUL6_5", "RCC_SYSCLKSOURCE_FOO"):
    try:
        ioc.number("x", bad)
    except SystemExit:
        pass
    else:
        sys.exit(f"{bad} should be rejected")
try:
    ioc.parse("Mcu.IP0=I2C1\n")
except SystemExit:
    pass
else:
    sys.exit("a .ioc without Mcu.UserName should be rejected")
print("ok")

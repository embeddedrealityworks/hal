#!/usr/bin/env python3
"""STM32CubeMX .ioc -> stm32 subproject options, as key=value lines on stdout.

Usage: ioc-parse.py <file.ioc>

meson.build reads the lines into the `ioc` dict and passes them to
subproject('stm32') as default options. Keys are stm32's option names
(subprojects/stm32/meson.options); `peripherals` is comma separated.
Instance names are not checked here: stm32's part-info.py rejects a name the
part does not have.
"""

import re
import sys
from pathlib import Path

# Mcu.IP entries that are not peripheral instances. RCC is always instantiated.
# shortcut: fixed list, add a name when a .ioc with other middleware fails to configure
NOT_INSTANCES = {
    "NVIC", "SYS", "RCC", "GPIO", "DEBUG",
    "FREERTOS", "FATFS", "LWIP", "MBEDTLS", "USB_DEVICE", "USB_HOST",
    "LIBJPEG", "PDM2PCM", "TOUCHSENSING", "GRAPHICS", "TOUCHGFX", "THREADX",
}
# CubeMX IP name -> instance name, where they differ.
RENAMES = {"CAN": "can1"}  # F1 single CAN

SYSCLK = {"PLLCLK": "pll", "HSE": "hse", "HSI": "hsi", "MSI": "msi", "HSI48": "hsi48"}

# RCC key -> stm32 option holding a number.
NUMBERS = {
    "PLLM": "pll_m", "PLLN": "pll_n", "PLLP": "pll_p", "PLLQ": "pll_q", "PLLR": "pll_r",
    "PLLMUL": "pll_n",       # F0/F1/F3/L0/L1 multiplier
    "HSEDivPLL": "pll_m",    # F1 PREDIV
    "PLLDIV": "pll_r",       # L0/L1
    "AHBCLKDivider": "ahb_div",
    "APB1CLKDivider": "apb1_div",
    "APB2CLKDivider": "apb2_div",
    "APB3CLKDivider": "apb3_div",
    "HSE_VALUE": "hse_hz",
}


def number(key: str, value: str) -> int:
    """'336' -> 336, 'RCC_PLLP_DIV4' -> 4, 'RCC_PLL_MUL16' -> 16."""
    m = re.fullmatch(r"(?:\w*?(?:DIV|MUL))?(\d+)", value)
    if not m:
        sys.exit(f"Error: {key}={value}: cannot read a number from it")
    return int(m.group(1))


def parse(text: str) -> dict[str, str]:
    kv: dict[str, str] = {}
    for line in text.splitlines():
        key, sep, value = line.partition("=")
        if sep and not key.startswith("#"):
            kv[key.strip()] = value.strip()

    mcu = kv.get("Mcu.UserName")
    if not mcu:
        sys.exit("Error: no Mcu.UserName in the .ioc")
    out = {"mcu": mcu}

    ips = [v for k, v in kv.items() if re.fullmatch(r"Mcu\.IP\d+", k)]
    instances = sorted({RENAMES.get(ip, ip.lower()) for ip in ips
                        if ip not in NOT_INSTANCES and "." not in ip})  # '.': X-CUBE packs
    if mcu.upper().startswith("STM32F1"):
        instances = sorted({*instances, "afio"})  # F1 pin remap; CubeMX does not list it
    out["peripherals"] = ",".join(instances)

    if src := kv.get("RCC.SYSCLKSource"):
        name = src.removeprefix("RCC_SYSCLKSOURCE_")
        if name not in SYSCLK:
            sys.exit(f"Error: RCC.SYSCLKSource={src} is not supported")
        out["sysclk_source"] = SYSCLK[name]

    if src := kv.get("RCC.PLLSourceVirtual"):
        m = re.fullmatch(r"RCC_PLLSOURCE_(HSI|HSE|MSI|HSI48)\w*", src)  # F1: HSI_DIV2
        if not m:
            sys.exit(f"Error: RCC.PLLSourceVirtual={src} is not supported")
        out["pll_source"] = m.group(1).lower()

    for rcc_key, option in NUMBERS.items():
        if (value := kv.get(f"RCC.{rcc_key}")) is not None:
            out[option] = str(number(rcc_key, value))

    # The OSC_IN pin mode says crystal or external clock.
    for k, v in kv.items():
        if k.endswith("OSC_IN.Mode") and "Clock-Source" in v:
            out["hse_mode"] = "bypass"

    if out.get("sysclk_source") == "msi" or out.get("pll_source") == "msi":
        # shortcut: MSI range enums are per family, set msi_hz in a machine file until mapped
        print("Warning: MSI selected, set stm32 option msi_hz yourself", file=sys.stderr)
    return out


def main() -> None:
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    out = parse(Path(sys.argv[1]).read_text())
    print("".join(f"{k}={v}\n" for k, v in out.items()), end="")


if __name__ == "__main__":
    main()

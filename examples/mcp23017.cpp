// Runs a light along the eight GPA pins of an MCP23017 on I2C1 (PB6 SCL,
// PB7 SDA, address 0x20). LD2 (PA5) blinks fast if the chip does not answer.
#include <drivers/mcp23017.hpp>
#include <hal/platform/gpio.hpp>
#include <hal/platform/i2c.hpp>

#include <cstdint>

namespace hal = erworks::hal;
using namespace hal::units;
using groov::literals::operator""_r;

namespace {
constexpr hal::pin<mcu::gpioa, 5>                   led{};
constexpr hal::pin<mcu::gpiob, 6>                   scl{};
constexpr hal::pin<mcu::gpiob, 7>                   sda{};
constexpr hal::i2c<mcu::i2c1, {.speed = 400 * kHz}> i2c1{};
constexpr hal::drivers::mcp23017<i2c1, 0x20>        io{};

void delay(std::uint32_t n) {
  for (std::uint32_t volatile i = 0; i < n; i = i + 1) {}
}

[[noreturn]] void fail() {
  for (bool on = true;; on = !on) {
    led.write(on);
    delay(20'0000);
  }
}
} // namespace

auto main() -> int {
  led.output();
  scl.alternate(4, hal::Drive::open_drain); // AF4 on F4; F1 default pins
  sda.alternate(4, hal::Drive::open_drain);
  i2c1.init();
  if (!hal::write(io("iodira"_r = std::uint8_t{0x00}))) { // all outputs
    fail();
  }
  for (std::uint8_t bit = 1;;
       bit              = static_cast<std::uint8_t>(bit << 1U | bit >> 7U)) {
    if (!hal::write(io("olata"_r = bit))) {
      fail();
    }
    delay(100'0000);
  }
}

// Reads a BME280 on I2C1 (PB6 SCL, PB7 SDA, address 0x76) every second and
// prints it on USART2, the ST-LINK virtual COM port (PA2), 115200 8N1:
//   T=2508 P=100653 H=56317   (0.01 °C, Pa, %RH * 1024)
#include <drivers/bme280.hpp>
#include <hal/platform/gpio.hpp>
#include <hal/platform/i2c.hpp>
#include <hal/platform/usart.hpp>

#include <array>
#include <cstdint>
#include <span>
#include <string_view>

namespace hal = erworks::hal;
using namespace hal::units;

namespace {
constexpr hal::pin<mcu::gpioa, 2>                         tx_pin{};
constexpr hal::pin<mcu::gpiob, 6>                         scl{};
constexpr hal::pin<mcu::gpiob, 7>                         sda{};
constexpr hal::usart<mcu::usart2, {.baud = 11'5200 * Hz}> uart{};
constexpr hal::i2c<mcu::i2c1, {.speed = 400 * kHz}>       i2c1{};
hal::drivers::bme280<i2c1, 0x76>                          sensor{};

void print(std::string_view s) {
  static_cast<void>(uart.write_now(
    std::span{reinterpret_cast<std::uint8_t const *>(s.data()), s.size()}));
}

void print(std::int32_t v) {
  std::array<char, 12> b{};
  auto                 i   = b.size();
  bool const           neg = v < 0;
  auto                 u =
    neg ? 0U - static_cast<std::uint32_t>(v) : static_cast<std::uint32_t>(v);
  do {
    b[--i]  = static_cast<char>('0' + u % 10);
    u      /= 10;
  } while (u != 0);
  if (neg) {
    b[--i] = '-';
  }
  print(std::string_view{b.data() + i, b.size() - i});
}

void delay() {
  for (std::uint32_t volatile i = 0; i < 400'0000; i = i + 1) {}
}
} // namespace

auto main() -> int {
  tx_pin.alternate(7);                      // AF7 on F4
  scl.alternate(4, hal::Drive::open_drain); // AF4 on F4; F1 default pins
  sda.alternate(4, hal::Drive::open_drain);
  uart.init();
  i2c1.init();
  if (!hal::wait(sensor.init())) {
    print("no BME280 at 0x76\n");
    while (true) {}
  }
  while (true) {
    if (auto const m = sensor.read_now()) {
      print("T=");
      print(m->temperature_cdeg);
      print(" P=");
      print(static_cast<std::int32_t>(m->pressure_pa));
      print(" H=");
      print(static_cast<std::int32_t>(m->humidity_q10));
      print("\n");
    }
    delay();
  }
}

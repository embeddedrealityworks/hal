// BME280 driver over fake I2C and SPI buses (a register file). The
// temperature and pressure calibration and readings are the datasheet's
// worked example (BMP280 datasheet 3.12: 25.08 °C, 100653.27 Pa); humidity
// is checked against the datasheet's double formula (55.00 %RH).
#include "fake_chip.hpp"

#include <drivers/bme280.hpp>

#include <boost/ut.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>

using boost::ut::expect;
using boost::ut::operator""_test;
namespace hal = erworks::hal;

namespace {
using fake::regs;

void put16(unsigned at, int v) {
  regs[at]     = static_cast<std::uint8_t>(v);
  regs[at + 1] = static_cast<std::uint8_t>(v >> 8);
}

void load_chip() {
  fake::reset();
  regs[0xD0]     = 0x60;
  int const tp[] = {27504, 26435, -1000, 36477, -10685, 3024,
                    2855,  140,   -7,    15500, -14600, 6000};
  for (unsigned i = 0; i < 12; ++i) {
    put16(0x88 + 2 * i, tp[i]);
  }
  // H1 75, H2 362, H3 0, H4 313, H5 50, H6 30
  regs[0xA1] = 75;
  put16(0xE1, 362);
  regs[0xE3] = 0;
  regs[0xE4] = 313 >> 4;
  regs[0xE5] = (313 & 0xF) | (50 & 0xF) << 4;
  regs[0xE6] = 50 >> 4;
  regs[0xE7] = 30;
  // adc_P 415148, adc_T 519888, adc_H 30000
  std::array<std::uint8_t, 8> const raw{0x65, 0x5A, 0xC0, 0x7E,
                                        0xED, 0x00, 0x75, 0x30};
  std::copy(raw.begin(), raw.end(), regs.begin() + 0xF7);
}

template <auto Bus, auto Sel>
void check() {
  load_chip();
  hal::drivers::bme280<Bus, Sel> sensor{};
  expect(hal::wait(sensor.init()).has_value());
  expect(regs[0xF2] == 0x01 and regs[0xF4] == 0x27 and regs[0xF5] == 0x20);
  auto const m = sensor.read_now();
  expect(m.has_value());
  expect(m->temperature_cdeg == 2508);
  expect(m->pressure_pa == 10'0653U);
  expect(m->humidity_q10 == 56317U); // 54.997 %RH
}
} // namespace

auto main() -> int {
  "on I2C: the datasheet example"_test = [] {
    check<fake::i2c<0x76>{}, 0x76>();
  };

  "on SPI: the same, with read/write address bits"_test = [] {
    check<fake::spi{}, fake::cs_pin{}>();
    for (auto const &w : fake::writes) {
      expect((w[0] & 0x80U) == 0U); // write header: bit 7 clear
    }
  };

  "a chip with another ID fails init"_test = [] {
    load_chip();
    regs[0xD0] = 0x58; // BMP280
    hal::drivers::bme280<fake::i2c<0x76>{}, 0x76> sensor{};
    expect(hal::wait(sensor.init()).error() == hal::Error::device);
  };

  "H4 and H5 share a byte and are signed"_test = [] {
    std::array<std::uint8_t, 33> b{};
    b[29]        = 0xFF; // H4 = -16 | 0x3 = -13
    b[30]        = 0x23;
    b[31]        = 0xFE; // H5 = -32 | 0x2 = -30
    auto const c = hal::drivers::bme280_detail::parse(b);
    expect(c.h4 == -13 and c.h5 == -30);
  };
}

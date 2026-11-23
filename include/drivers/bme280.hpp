#pragma once

// Bosch BME280 humidity, pressure and temperature sensor, on I2C (address
// 0x76 or 0x77) or SPI (mode 0 or 3, up to 10 MHz, chip select pin):
//   hal::drivers::bme280<i2c1, 0x76> sensor{};   // or bme280<spi1, cs>
//   hal::wait(sensor.init());
//   auto m = sensor.read_now(); // m->temperature_cdeg ...
// init() starts normal mode, oversampling x1 on all three, a new sample every
// 62.5 ms, filter off. The control registers are a groov group, to change
// that afterwards: hal::write(sensor("ctrl_meas.osrs_t"_f = std::uint8_t{2})).
#include <hal/device.hpp>
#include <hal/error.hpp>
#include <hal/reg_bus.hpp>
#include <hal/sender.hpp>

#include <async/just.hpp>
#include <async/let_value.hpp>
#include <async/then.hpp>
#include <async/variant_sender.hpp>
#include <groov/groov.hpp>

#include <array>
#include <cstdint>
#include <span>
#include <type_traits>

namespace erworks::hal::drivers {

namespace bme280_detail {

  struct calibration {
    std::uint16_t t1;
    std::int16_t  t2, t3;
    std::uint16_t p1;
    std::int16_t  p2, p3, p4, p5, p6, p7, p8, p9;
    std::uint8_t  h1;
    std::int16_t  h2;
    std::uint8_t  h3;
    std::int16_t  h4, h5;
    std::int8_t   h6;
  };

  struct measurement {
    std::int32_t  temperature_cdeg; // 0.01 °C
    std::uint32_t pressure_pa;
    std::uint32_t humidity_q10; // %RH * 1024
  };

  // Calibration from registers 0x88..0xA1 (26 bytes) and 0xE1..0xE7 (7 bytes).
  constexpr auto parse(std::span<std::uint8_t const, 33> b) -> calibration {
    auto u16 = [&](unsigned i) {
      return static_cast<std::uint16_t>(b[i] | b[i + 1] << 8U);
    };
    auto s16 = [&](unsigned i) {
      return static_cast<std::int16_t>(u16(i));
    };
    return {
      .t1 = u16(0),
      .t2 = s16(2),
      .t3 = s16(4),
      .p1 = u16(6),
      .p2 = s16(8),
      .p3 = s16(10),
      .p4 = s16(12),
      .p5 = s16(14),
      .p6 = s16(16),
      .p7 = s16(18),
      .p8 = s16(20),
      .p9 = s16(22),
      .h1 = b[25],
      .h2 = s16(26),
      .h3 = b[28],
      .h4 = static_cast<std::int16_t>(static_cast<std::int8_t>(b[29]) * 16 |
                                      (b[30] & 0xF)),
      .h5 = static_cast<std::int16_t>(static_cast<std::int8_t>(b[31]) * 16 |
                                      b[30] >> 4U),
      .h6 = static_cast<std::int8_t>(b[32]),
    };
  }

  // The datasheet's integer formulas (BME280 section 4.2.3), from the raw
  // 0xF7..0xFE burst.
  constexpr auto compensate(calibration const               &c,
                            std::span<std::uint8_t const, 8> r) -> measurement {
    std::int32_t const adc_p = r[0] << 12 | r[1] << 4 | r[2] >> 4;
    std::int32_t const adc_t = r[3] << 12 | r[4] << 4 | r[5] >> 4;
    std::int32_t const adc_h = r[6] << 8 | r[7];

    std::int32_t const t1 = c.t1;
    std::int32_t const v1 = (((adc_t >> 3) - (t1 << 1)) * c.t2) >> 11;
    std::int32_t const v2 =
      (((((adc_t >> 4) - t1) * ((adc_t >> 4) - t1)) >> 12) * c.t3) >> 14;
    std::int32_t const t_fine = v1 + v2;

    measurement m{.temperature_cdeg = (t_fine * 5 + 128) >> 8,
                  .pressure_pa      = 0,
                  .humidity_q10     = 0};

    std::int64_t p1  = std::int64_t{t_fine} - 12'8000;
    std::int64_t p2  = p1 * p1 * c.p6;
    p2              += (p1 * c.p5) * (std::int64_t{1} << 17);
    p2              += std::int64_t{c.p4} << 35;
    p1 = ((p1 * p1 * c.p3) >> 8) + (p1 * c.p2) * (std::int64_t{1} << 12);
    p1 = (((std::int64_t{1} << 47) + p1) * c.p1) >> 33;
    if (p1 != 0) { // 0 only with no calibration
      std::int64_t p        = 104'8576 - adc_p;
      p                     = ((p * (std::int64_t{1} << 31)) - p2) * 3125 / p1;
      std::int64_t const q1 = (c.p9 * (p >> 13) * (p >> 13)) >> 25;
      std::int64_t const q2 = (c.p8 * p) >> 19;
      p                     = ((p + q1 + q2) >> 8) + (std::int64_t{c.p7} << 4);
      m.pressure_pa         = static_cast<std::uint32_t>(p >> 8); // from Q24.8
    }

    std::int32_t h = t_fine - 76800;
    h = ((((adc_h << 14) - (std::int32_t{c.h4} << 20) - (c.h5 * h)) + 16384) >>
         15) *
        (((((((h * c.h6) >> 10) * (((h * c.h3) >> 11) + 32768)) >> 10) +
           209'7152) *
            c.h2 +
          8192) >>
         14);
    h = h - (((((h >> 15) * (h >> 15)) >> 7) * c.h1) >> 4);
    h = h < 0 ? 0 : (h > 4'1943'0400 ? 4'1943'0400 : h);
    m.humidity_q10 = static_cast<std::uint32_t>(h >> 12);
    return m;
  }

} // namespace bme280_detail

namespace bme280_detail {
  using u8 = std::uint8_t;
  using groov::field;
  using groov::reg;

  template <auto Dev>
  using proto =
    std::conditional_t<decltype(Dev)::is_spi, spi_bit7_read, reg_address>;

  // Control registers. Calibration (0x88.., 0xE1..) and data (0xF7..0xFE)
  // are read as bursts, the data in one so it comes from one sample.
  template <auto Dev>
  using regs = groov::group<
    "bme280",
    reg_bus<Dev, proto<Dev>>,
    reg<"id", u8, u8{0xD0}, read_only>,
    reg<"reset", u8, u8{0xE0}>, // 0xB6 resets
    reg<"ctrl_hum", u8, u8{0xF2}, groov::w::replace, field<"osrs_h", u8, 2, 0>>,
    reg<"status",
        u8,
        u8{0xF3},
        read_only,
        field<"measuring", bool, 3, 3, read_only>,
        field<"im_update", bool, 0, 0, read_only>>,
    reg<"ctrl_meas",
        u8,
        u8{0xF4},
        groov::w::replace,
        field<"osrs_t", u8, 7, 5>,
        field<"osrs_p", u8, 4, 2>,
        field<"mode", u8, 1, 0>>,
    reg<"config",
        u8,
        u8{0xF5},
        groov::w::replace,
        field<"t_sb", u8, 7, 5>,
        field<"filter", u8, 4, 2>,
        field<"spi3w_en", bool, 0, 0>>>;
} // namespace bme280_detail

template <auto Bus, auto Sel>
struct bme280 : bme280_detail::regs<device_for<Bus, Sel>>, blocking {
  using regs        = bme280_detail::regs<device_for<Bus, Sel>>;
  using measurement = bme280_detail::measurement;

  // Checks the chip ID, reads the calibration and starts measuring.
  [[nodiscard]] auto init() {
    using groov::literals::operator""_r;
    using groov::literals::operator""_f;
    regs const r{};
    return groov::read(r / "id"_r) | async::let_value([](auto const &id) {
             std::uint8_t const v = id;
             return async::make_variant_sender(
               v == 0x60,
               [] {
                 return async::just();
               },
               [] {
                 return async::just_error(Error::device);
               });
           }) |
           async::let_value([this] {
             return bus::read_block(0x88, std::span{raw_cal_}.first<26>());
           }) |
           async::let_value([this] {
             return bus::read_block(0xE1, std::span{raw_cal_}.last<7>());
           }) |
           async::let_value([this, r] {
             cal_ = bme280_detail::parse(raw_cal_);
             // Humidity first: it takes effect with the ctrl_meas write.
             return groov::write(r("ctrl_hum.osrs_h"_f = std::uint8_t{1}));
           }) |
           async::let_value([r] {
             return groov::write(r("config.t_sb"_f     = std::uint8_t{1},
                                   "config.filter"_f   = std::uint8_t{0},
                                   "config.spi3w_en"_f = false));
           }) |
           async::let_value([r] {
             return groov::write(r("ctrl_meas.osrs_t"_f = std::uint8_t{1},
                                   "ctrl_meas.osrs_p"_f = std::uint8_t{1},
                                   "ctrl_meas.mode"_f   = std::uint8_t{3}));
           });
  }

  // The latest sample.
  [[nodiscard]] auto read() {
    return bus::read_block(0xF7, buf_) | async::then([this] {
             return bme280_detail::compensate(cal_, buf_);
           });
  }

private:
  using bus = typename regs::bus_t;

  std::array<std::uint8_t, 8>  buf_{};
  std::array<std::uint8_t, 33> raw_cal_{};
  bme280_detail::calibration   cal_{};
};

} // namespace erworks::hal::drivers

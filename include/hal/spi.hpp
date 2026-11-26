#pragma once

// SPI controller interface: 8-bit frames, chip select by the caller (a
// hal::pin). The platform bus implements one primitive and gets the rest
// from spi_base:
//
//   template <auto G, hal::spi_config C>
//   struct spi : hal::spi_base {           // stm32hal
//     // Full duplex over the longer of tx and rx; a short tx is padded with
//     // 0xFF. Done when the last bit has left, so chip select can go up.
//     auto transfer(std::span<std::uint8_t const> tx, std::span<std::uint8_t> rx,
//                   hal::milliseconds timeout) const -> hal::result<>;
//   };
#include <hal/error.hpp>
#include <hal/time.hpp>
#include <hal/units.hpp>

#include <concepts>
#include <cstdint>
#include <span>

namespace erworks::hal {

// CPOL and CPHA as the usual mode number.
enum class SpiMode : std::uint8_t { mode0, mode1, mode2, mode3 };

struct spi_config {
  hertz_t max_speed = 1'000'000 * mp_units::si::hertz; // fastest at or under
  SpiMode mode      = SpiMode::mode0;
  bool    lsb_first = false;
};

template <typename T>
concept spi_bus = requires(T const &b, std::span<std::uint8_t const> tx,
                           std::span<std::uint8_t> rx, milliseconds t) {
  { b.transfer(tx, rx, t) } -> std::same_as<result<>>;
};

struct spi_base {
  auto write(this spi_bus auto const &self, std::span<std::uint8_t const> tx,
             milliseconds timeout) -> result<> {
    return self.transfer(tx, {}, timeout);
  }

  auto read(this spi_bus auto const &self, std::span<std::uint8_t> rx,
            milliseconds timeout) -> result<> {
    return self.transfer({}, rx, timeout);
  }
};

} // namespace erworks::hal

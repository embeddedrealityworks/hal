#pragma once

// SPI, the platform-independent part. A platform's <hal/platform/spi.hpp>
// provides hal::spi<Instance, spi_config> satisfying spi_bus, with init():
// controller, 8-bit frames, the fastest clock at or under max_speed, chip
// select by the caller (hal::spi_device).
#include <hal/sender.hpp>
#include <hal/units.hpp>

#include <async/concepts.hpp>

#include <cstdint>
#include <span>

namespace erworks::hal {

// CPOL and CPHA as the usual mode number.
enum class spi_mode : std::uint8_t { mode0, mode1, mode2, mode3 };

struct spi_config {
  hertz_t  max_speed = 100'0000 * mp_units::si::hertz;
  spi_mode mode      = spi_mode::mode0;
  bool     lsb_first = false;
};

// What spi_device needs from an SPI bus. A short tx is padded with 0xFF; rx
// may be shorter than tx.
template <typename T>
concept spi_bus = requires(
  T const &t, std::span<std::uint8_t const> tx, std::span<std::uint8_t> rx) {
  { t.transfer(tx, rx) } -> async::sender;
  { t.write(tx) } -> async::sender;
  { t.read(rx) } -> async::sender;
};

} // namespace erworks::hal

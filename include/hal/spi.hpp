#pragma once

/// @file
/// SPI controller interface: 8-bit frames, chip select by the caller (a
/// hal::pin). The platform bus implements one primitive and gets the rest
/// from spi_base:
///
/// @code
/// template <auto G, hal::spi_config C>
/// struct spi : hal::spi_base {           // stm32hal
///   // Full duplex over the longer of tx and rx; a short tx is padded with
///   // 0xFF. Done when the last bit has left, so chip select can go up.
///   auto transfer(std::span<std::uint8_t const> tx, std::span<std::uint8_t> rx,
///                 hal::milliseconds timeout) const -> hal::result<>;
/// };
/// @endcode
#include <hal/error.hpp>
#include <hal/time.hpp>
#include <hal/units.hpp>

#include <concepts>
#include <cstdint>
#include <span>

namespace erworks::hal {

/// Clock polarity and phase (CPOL, CPHA) as the usual mode number.
enum class SpiMode : std::uint8_t { mode0, mode1, mode2, mode3 };

/// Bus settings for a platform SPI controller.
struct spi_config {
  hertz_t max_speed = 1'000'000 * mp_units::si::hertz; ///< The fastest SCK at or under this the controller can divide to.
  SpiMode mode      = SpiMode::mode0;                  ///< Clock polarity and phase.
  bool    lsb_first = false;                           ///< Bit order; MSB first by default.
};

/// A controller: `transfer(tx, rx, timeout)`, full duplex over the longer of
/// tx and rx.
/// @tparam T the bus type.
template <typename T>
concept spi_bus = requires(T const &b, std::span<std::uint8_t const> tx,
                           std::span<std::uint8_t> rx, milliseconds t) {
  { b.transfer(tx, rx, t) } -> std::same_as<result<>>;
};

/// Adds write() and read() to a platform controller (an spi_bus that derives from it). Chip select is the caller's.
struct spi_base {
  /// Sends tx, ignoring what comes back.
  /// @param self the platform object (deducing this).
  /// @param tx the bytes.
  /// @param timeout for the whole transfer.
  /// @return nothing, or Error::timeout.
  auto write(this spi_bus auto const &self, std::span<std::uint8_t const> tx,
             milliseconds timeout) -> result<> {
    return self.transfer(tx, {}, timeout);
  }

  /// Reads rx.size() bytes, sending 0xFF.
  /// @param self the platform object (deducing this).
  /// @param rx where the bytes go.
  /// @param timeout for the whole transfer.
  /// @return nothing, or Error::timeout.
  auto read(this spi_bus auto const &self, std::span<std::uint8_t> rx,
            milliseconds timeout) -> result<> {
    return self.transfer({}, rx, timeout);
  }
};

} // namespace erworks::hal

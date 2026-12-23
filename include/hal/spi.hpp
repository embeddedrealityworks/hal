#pragma once

/// @defgroup spi SPI
/// SPI controller interface. The bus does not drive chip select; see
/// `with_chip_select`.
#include <hal/error.hpp>
#include <hal/gpio.hpp>
#include <hal/units.hpp>

#include <async/completion_tags.hpp>
#include <async/concepts.hpp>
#include <async/just_result_of.hpp>
#include <async/observe.hpp>
#include <async/sequence.hpp>

#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>

namespace erworks::hal {
/// @addtogroup spi
/// @{

/// Clock polarity and phase (CPOL, CPHA) as the usual mode number.
enum class SpiMode : std::uint8_t { mode0, mode1, mode2, mode3 };

enum class BitOrder : std::uint8_t { msb_first, lsb_first };

namespace defaults {
  /// @addtogroup spi
  /// @{
  inline constexpr hertz     spi_max_speed = 1'000'000 * mp_units::si::hertz;
  /// Sent when there is nothing left to send.
  inline constexpr std::byte spi_filler{0xFF};
  /// @}
} // namespace defaults

/// Bus settings.
struct spi_config {
  hertz    max_speed = defaults::spi_max_speed; ///< SCK is at most this.
  SpiMode  mode      = SpiMode::mode0;
  BitOrder bit_order = BitOrder::msb_first;
};

/// A platform SPI controller. `transfer_impl(tx, rx)` returns a sender that
/// clocks the longer of tx and rx, full duplex: a short tx is padded with
/// `defaults::spi_filler`, and bytes beyond rx are dropped. It completes when
/// the last bit has left, so chip select can be released, or fails with an
/// Error.
template <typename T>
concept spi_driver =
  requires(T &driver, std::span<const std::byte> tx, std::span<std::byte> rx) {
    { driver.transfer_impl(tx, rx) } -> async::sender_of<async::set_value_t()>;
  };

/// Base of a platform SPI controller. One transfer at a time. Buffers must stay
/// alive until the sender completes.
struct spi {
  /// Sends tx while filling rx.
  [[nodiscard]] auto transfer(this spi_driver auto      &self,
                              std::span<const std::byte> tx,
                              std::span<std::byte> rx) -> async::sender auto {
    return self.transfer_impl(tx, rx);
  }

  /// Sends tx and drops what comes back.
  [[nodiscard]] auto write(this spi_driver auto      &self,
                           std::span<const std::byte> tx) -> async::sender
    auto {
    return self.transfer_impl(tx, {});
  }

  /// Fills rx while sending `defaults::spi_filler`.
  [[nodiscard]] auto read(this spi_driver auto &self, std::span<std::byte> rx)
    -> async::sender auto {
    return self.transfer_impl({}, rx);
  }
};

/// Drives an active-low chip select around a transfer, or several in sequence:
/// low before it starts, high once it completes, fails or is stopped.
/// @param chip_select configure it with `Level::high` as its initial level. It
/// must stay alive until the sender completes.
/// @param transfer any sender; its outcome is passed on unchanged.
[[nodiscard]] auto with_chip_select(gpio_output_driver auto &chip_select,
                                    async::sender auto     &&transfer)
  -> async::sender auto {
  return async::just_result_of([&chip_select] {
           chip_select.write_impl(Level::low);
         }) |
         async::seq(std::forward<decltype(transfer)>(transfer)) |
         async::observe([&chip_select] {
           chip_select.write_impl(Level::high);
         });
}

/// @}
} // namespace erworks::hal

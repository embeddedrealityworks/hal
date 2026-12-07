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
///
/// A bus with an interrupt also implements begin_transfer(tx, rx), which its
/// ISR ends with complete_transfer(r), and names an async trigger
/// (xfer_trigger). It then gets async_transfer(), a sender.
#include <hal/error.hpp>
#include <hal/time.hpp>
#include <hal/units.hpp>

#include <async/just.hpp>
#include <async/just_result_of.hpp>
#include <async/let_value.hpp>
#include <async/schedulers/trigger_manager.hpp>
#include <async/schedulers/trigger_scheduler.hpp>
#include <async/variant_sender.hpp>
#include <async/when_all.hpp>
#include <stdx/ct_string.hpp>

#include <concepts>
#include <cstdint>
#include <span>
#include <type_traits>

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

/// A controller with an interrupt: `begin_transfer(tx, rx)` starts a
/// transfer that its ISR ends with spi_base::complete_transfer(), and
/// `xfer_trigger` names the async trigger.
/// @tparam T the bus type.
template <typename T>
concept irq_spi_bus = spi_bus<T> and requires(T const &b, std::span<std::uint8_t const> tx,
                                              std::span<std::uint8_t> rx) {
  b.begin_transfer(tx, rx);
  T::xfer_trigger;
};

/// What an SPI target (the MCU clocked by another controller, chip select on
/// its NSS pin) does: `exchange(in)` for each byte received, in the bus ISR,
/// returns the byte to send next.
/// @tparam H the handler type.
template <typename H>
concept spi_target_handler = requires(std::uint8_t in) {
  { H::exchange(in) } -> std::same_as<std::uint8_t>;
};

namespace detail {
  /// How the last async_transfer ended, per bus, by trigger name.
  template <stdx::ct_string Trigger>
  inline bool spi_failed{};
  template <stdx::ct_string Trigger>
  inline Error spi_error{};
} // namespace detail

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

  /// A sender for transfer(tx, rx) that completes in the bus ISR after the
  /// last byte; chip select is the caller's, around it. One transfer at a
  /// time, no polled one meanwhile; tx and rx must outlive it.
  /// shortcut: no timeout (the controller clocks every byte itself, so it
  /// always ends).
  /// @param self the platform object (deducing this).
  /// @param tx bytes sent; a short tx is padded with 0xFF.
  /// @param rx bytes received.
  [[nodiscard]] auto async_transfer(this irq_spi_bus auto const &self, std::span<std::uint8_t const> tx,
                                    std::span<std::uint8_t> rx) {
    using bus = std::remove_cvref_t<decltype(self)>;
    // when_all starts in order: the trigger waits before the IRQ can fire.
    return async::when_all(async::trigger_scheduler<bus::xfer_trigger>{}.schedule(),
                           async::just_result_of([=] { self.begin_transfer(tx, rx); })) |
           async::let_value([] {
             return async::make_variant_sender(
               not detail::spi_failed<bus::xfer_trigger>, [] { return async::just(); },
               [e = detail::spi_error<bus::xfer_trigger>] { return async::just_error(e); });
           });
  }

  /// For the bus ISR: ends the transfer begin_transfer() started.
  /// @param self the platform object (deducing this).
  /// @param r how it ended.
  void complete_transfer(this irq_spi_bus auto const &self, result<> r) {
    using bus = std::remove_cvref_t<decltype(self)>;
    detail::spi_failed<bus::xfer_trigger> = not r;
    detail::spi_error<bus::xfer_trigger>  = r.error_or(Error::bus);
    async::run_triggers<bus::xfer_trigger>();
  }
};

} // namespace erworks::hal

#pragma once

/// @file
/// Serial (UART) interface. The platform port implements three primitives and
/// gets write() and read() from serial_base, with a timeout for the whole call
/// on the platform clock:
///
/// @code
/// template <auto G, hal::serial_config C>
/// struct usart : hal::serial_base<hal::clock> {   // stm32hal
///   auto try_put(std::uint8_t) const -> bool;      // false: TX register full
///   auto flushed() const -> bool;                  // last stop bit sent
///   auto try_get() const -> hal::result<std::optional<std::uint8_t>>;
/// };
/// auto r = vcp.write(std::string_view{"tick\r\n"}, 10 * ms);
/// @endcode
///
/// A port with a transmit interrupt also implements tx_irq(bool) and names an
/// async trigger (tx_trigger); its ISR flow calls on_tx_irq(). It then gets
/// async_write(), a sender that completes from that interrupt.
#include <hal/error.hpp>
#include <hal/time.hpp>
#include <hal/units.hpp>

#include <async/just_result_of.hpp>
#include <async/schedulers/trigger_manager.hpp>
#include <async/schedulers/trigger_scheduler.hpp>
#include <async/when_all.hpp>
#include <stdx/ct_string.hpp>

#include <concepts>
#include <cstdint>
#include <optional>
#include <ranges>
#include <span>
#include <type_traits>

namespace erworks::hal {

/// Parity bit.
enum class parity : std::uint8_t {
  none, ///< No parity bit.
  even, ///< Even parity.
  odd,  ///< Odd parity.
};

/// Stop bits.
enum class stop_bits : std::uint8_t {
  one,          ///< 1.
  two,          ///< 2.
  half,         ///< 0.5 (smartcard).
  one_and_half, ///< 1.5 (smartcard).
};

/// What the line carries besides plain UART framing.
enum class serial_mode : std::uint8_t {
  uart,      ///< Plain asynchronous.
  rs485,     ///< DE pin driven around each transmission.
  half_duplex, ///< TX pin only, both ways (1-Wire, some servos).
  lin,       ///< LIN: break detection and generation.
  irda,      ///< IrDA SIR encoding.
  smartcard, ///< ISO 7816 with clock out.
};

/// Line settings for a platform UART. The defaults are 8N1.
/// A port supports what its IP can; others are a compile error there.
struct serial_config {
  hertz_t      baud      = 115'200 * mp_units::si::hertz; ///< Bit rate.
  std::uint8_t data_bits = 8;                             ///< 7, 8 or 9 (parity not counted).
  hal::parity  parity    = hal::parity::none;                 ///< Parity bit.
  hal::stop_bits stop    = hal::stop_bits::one;               ///< Stop bits.
  serial_mode  mode      = serial_mode::uart;             ///< Line mode.
};

/// A port: `try_put(byte)` (false while the TX register is full),
/// `flushed()` (the last stop bit has left) and `try_get()` (a byte, nothing
/// yet, or a line error).
/// @tparam T the port type.
template <typename T>
concept serial_port = requires(T const &p, std::uint8_t b) {
  { p.try_put(b) } -> std::same_as<bool>;
  { p.flushed() } -> std::same_as<bool>;
  { p.try_get() } -> std::same_as<result<std::optional<std::uint8_t>>>;
};

/// A port with a transmit interrupt: `tx_irq(on)` and the async trigger
/// `tx_trigger`; its ISR calls serial_base::on_tx_irq().
/// @tparam T the port type.
template <typename T>
concept irq_serial_port = serial_port<T> and requires(T const &p) {
  p.tx_irq(true);
  T::tx_trigger;
};

namespace detail {
  /// The bytes an async_write still has to send, per port: by trigger name,
  /// as the ISR may see the port as its IP base type.
  template <stdx::ct_string Trigger>
  inline std::span<std::uint8_t const> tx_pending{};
} // namespace detail

/// Adds write(), read() and async_write() to a platform port (a serial_port
/// that derives from it).
/// @tparam Clock the clock the timeouts run on.
template <monotonic_clock Clock>
struct serial_base {
  /// Sends bytes or chars; done when the last stop bit has left.
  /// @param self the platform object (deducing this).
  /// @param tx any range of bytes or chars (a string_view, an array).
  /// @param timeout for the whole write.
  /// @return nothing, or Error::timeout.
  template <std::ranges::input_range R>
    requires std::convertible_to<std::ranges::range_value_t<R>, std::uint8_t>
  auto write(this serial_port auto const &self, R const &tx,
             milliseconds timeout) -> result<> {
    auto const expired = Clock{}.deadline(timeout);
    for (auto const b : tx) {
      while (not self.try_put(static_cast<std::uint8_t>(b))) {
        if (expired()) {
          return std::unexpected(Error::timeout);
        }
      }
    }
    while (not self.flushed()) {
      if (expired()) {
        return std::unexpected(Error::timeout);
      }
    }
    return {};
  }

  /// Fills rx, or stops at the first line error.
  /// @param self the platform object (deducing this).
  /// @param rx where the bytes go.
  /// @param timeout for the whole read.
  /// @return nothing, or Error::timeout, Error::overrun, Error::bus (framing, noise).
  auto read(this serial_port auto const &self, std::span<std::uint8_t> rx,
            milliseconds timeout) -> result<> {
    auto const expired = Clock{}.deadline(timeout);
    for (auto &b : rx) {
      while (true) {
        auto const got = self.try_get();
        if (not got) {
          return std::unexpected(got.error());
        }
        if (*got) {
          b = **got;
          break;
        }
        if (expired()) {
          return std::unexpected(Error::timeout);
        }
      }
    }
    return {};
  }

  /// A sender that completes, in the port's ISR, once the last byte is in the
  /// transmitter (not yet on the line). One write at a time; tx must outlive it.
  /// @param self the platform object (deducing this).
  /// @param tx the bytes.
  [[nodiscard]] auto async_write(this irq_serial_port auto const &self,
                                 std::span<std::uint8_t const> tx) {
    using port = std::remove_cvref_t<decltype(self)>;
    // when_all starts in order: the trigger waits before the IRQ can fire.
    return async::when_all(
      async::trigger_scheduler<port::tx_trigger>{}.schedule(),
      async::just_result_of([tx, self] {
        detail::tx_pending<port::tx_trigger> = tx;
        self.tx_irq(true);
      }));
  }

  /// For the port's ISR, on transmit-empty: sends the next byte, or ends the write.
  /// @param self the platform object (deducing this).
  void on_tx_irq(this irq_serial_port auto const &self) {
    using port    = std::remove_cvref_t<decltype(self)>;
    auto &pending = detail::tx_pending<port::tx_trigger>;
    if (pending.empty()) {
      self.tx_irq(false);
      async::run_triggers<port::tx_trigger>();
    } else if (self.try_put(pending.front())) {
      pending = pending.subspan(1);
    }
  }
};

} // namespace erworks::hal

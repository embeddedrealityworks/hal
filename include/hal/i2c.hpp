#pragma once

/// @file
/// I2C controller interface. The platform bus implements one primitive and
/// gets the rest from i2c_base:
///
/// @code
/// template <auto G, hal::i2c_config C>
/// struct i2c : hal::i2c_base {           // stm32hal
///   // tx, then a repeated start and rx; either may be empty, both empty
///   // only addresses the device.
///   auto transfer(std::uint8_t addr, std::span<std::uint8_t const> tx,
///                 std::span<std::uint8_t> rx, hal::milliseconds timeout) const
///     -> hal::result<>;
/// };
/// auto id = bus.read_reg(0x48, 0x0F, 10 * ms);   // hal::result<std::uint8_t>
/// @endcode
///
/// Addresses are 7-bit. A NACK is Error::nack, a lost bus Error::arbitration.
///
/// A bus with interrupts also implements begin_write(addr, tx), which starts a
/// write that its ISRs finish with complete_write(r), and names an async
/// trigger (tx_trigger). It then gets async_write(), a sender that completes
/// from those interrupts, with the bus error as its error.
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

#include <array>
#include <concepts>
#include <cstdint>
#include <span>
#include <type_traits>

namespace erworks::hal {

/// Bus settings for a platform I2C controller.
struct i2c_config {
  hertz_t speed = 100'000 * mp_units::si::hertz; ///< SCL clock, up to 400 kHz.
};

/// A controller: `transfer(addr, tx, rx, timeout)` writes tx, then (repeated
/// start) reads rx, from 7-bit address addr.
/// @tparam T the bus type.
template <typename T>
concept i2c_bus = requires(T const &b, std::uint8_t addr,
                           std::span<std::uint8_t const> tx,
                           std::span<std::uint8_t> rx, milliseconds t) {
  { b.transfer(addr, tx, rx, t) } -> std::same_as<result<>>;
};

/// A controller with interrupts: `begin_write(addr, tx)` starts a write that
/// its ISR ends with i2c_base::complete_write(), and `tx_trigger` names the
/// async trigger.
/// @tparam T the bus type.
template <typename T>
concept irq_i2c_bus = i2c_bus<T> and requires(T const &b, std::uint8_t addr,
                                              std::span<std::uint8_t const> tx) {
  b.begin_write(addr, tx);
  T::tx_trigger;
};

/// What an I2C target (the MCU answering at its own address) does with the
/// controller's transfers: `received(bytes)` once a write ends (STOP or a
/// repeated START), in the bus ISR; `requested()` for each byte the
/// controller reads, also in the ISR.
/// @code
/// struct regs {
///   static void received(std::span<std::uint8_t const> b);   // b[0] a register number...
///   static auto requested() -> std::uint8_t;                 // the next byte out
/// };
/// using target = hal::i2c_target<mcu::i2c1, 0x42, regs>;     // stm32hal
/// @endcode
/// @tparam H the handler type.
template <typename H>
concept i2c_target_handler = requires(std::span<std::uint8_t const> rx) {
  { H::received(rx) } -> std::same_as<void>;
  { H::requested() } -> std::same_as<std::uint8_t>;
};

namespace detail {
  /// How the last async_write ended, per bus, by trigger name. Not a
  /// result<>: GCC 14 put that, keyed by a ct_string, in .rodata.
  template <stdx::ct_string Trigger>
  inline bool i2c_failed{};
  template <stdx::ct_string Trigger>
  inline Error i2c_error{};
} // namespace detail

/// Adds the usual transfers and an async write to a platform controller (an i2c_bus that derives from it). Addresses are 7-bit.
struct i2c_base {
  /// Writes tx to the device.
  /// @param self the platform object (deducing this).
  /// @param addr 7-bit device address.
  /// @param tx the bytes.
  /// @param timeout for the whole transfer.
  /// @return nothing, or Error::nack, Error::timeout, Error::bus, Error::arbitration.
  auto write(this i2c_bus auto const &self, std::uint8_t addr,
             std::span<std::uint8_t const> tx, milliseconds timeout)
    -> result<> {
    return self.transfer(addr, tx, {}, timeout);
  }

  /// Reads rx.size() bytes from the device.
  /// @param self the platform object (deducing this).
  /// @param addr 7-bit device address.
  /// @param rx where the bytes go.
  /// @param timeout for the whole transfer.
  /// @return nothing, or an Error as write().
  auto read(this i2c_bus auto const &self, std::uint8_t addr,
            std::span<std::uint8_t> rx, milliseconds timeout) -> result<> {
    return self.transfer(addr, {}, rx, timeout);
  }

  /// Writes tx, then reads rx after a repeated start.
  /// @param self the platform object (deducing this).
  /// @param addr 7-bit device address.
  /// @param tx the bytes written first (usually a register address).
  /// @param rx where the bytes read go.
  /// @param timeout for the whole transfer.
  /// @return nothing, or an Error as write().
  auto write_read(this i2c_bus auto const &self, std::uint8_t addr,
                  std::span<std::uint8_t const> tx, std::span<std::uint8_t> rx,
                  milliseconds timeout) -> result<> {
    return self.transfer(addr, tx, rx, timeout);
  }

  /// Whether a device answers (ACKs) at addr: an empty write.
  /// @param self the platform object (deducing this).
  /// @param addr 7-bit device address.
  /// @param timeout for the transfer.
  /// @return nothing when it ACKs, Error::nack when nobody does.
  auto probe(this i2c_bus auto const &self, std::uint8_t addr,
             milliseconds timeout) -> result<> {
    return self.transfer(addr, {}, {}, timeout);
  }

  /// Reads one register: a one-byte register address, a one-byte value (most
  /// sensors and expanders).
  /// @param self the platform object (deducing this).
  /// @param addr 7-bit device address.
  /// @param reg the register address.
  /// @param timeout for the whole transfer.
  /// @return the value, or an Error as write().
  auto read_reg(this i2c_bus auto const &self, std::uint8_t addr,
                std::uint8_t reg, milliseconds timeout)
    -> result<std::uint8_t> {
    std::array<std::uint8_t, 1> const tx{reg};
    std::array<std::uint8_t, 1>       rx{};
    if (auto r = self.transfer(addr, tx, rx, timeout); not r) {
      return std::unexpected(r.error());
    }
    return rx[0];
  }

  /// Writes one register: a one-byte register address, a one-byte value.
  /// @param self the platform object (deducing this).
  /// @param addr 7-bit device address.
  /// @param reg the register address.
  /// @param value the value.
  /// @param timeout for the whole transfer.
  /// @return nothing, or an Error as write().
  auto write_reg(this i2c_bus auto const &self, std::uint8_t addr,
                 std::uint8_t reg, std::uint8_t value, milliseconds timeout)
    -> result<> {
    std::array<std::uint8_t, 2> const tx{reg, value};
    return self.transfer(addr, tx, {}, timeout);
  }

  /// A sender that writes tx and completes, in the bus ISR, after the STOP; it
  /// fails with the transfer's Error. One write at a time, and no polled
  /// transfer meanwhile. tx must outlive it.
  /// shortcut: no timeout, a device holding SCL low stalls it; add a deadline
  /// from the tick when an image needs to recover from that.
  /// @param self the platform object (deducing this).
  /// @param addr 7-bit device address.
  /// @param tx the bytes.
  [[nodiscard]] auto async_write(this irq_i2c_bus auto const &self,
                                 std::uint8_t addr,
                                 std::span<std::uint8_t const> tx) {
    using bus = std::remove_cvref_t<decltype(self)>;
    // when_all starts in order: the trigger waits before the IRQ can fire.
    return async::when_all(
             async::trigger_scheduler<bus::tx_trigger>{}.schedule(),
             async::just_result_of([=] { self.begin_write(addr, tx); })) |
           async::let_value([] {
             return async::make_variant_sender(
               not detail::i2c_failed<bus::tx_trigger>,
               [] { return async::just(); },
               [e = detail::i2c_error<bus::tx_trigger>] {
                 return async::just_error(e);
               });
           });
  }

  /// For the bus ISRs: ends the write begin_write() started.
  /// @param self the platform object (deducing this).
  /// @param r how it ended.
  void complete_write(this irq_i2c_bus auto const &self, result<> r) {
    using bus = std::remove_cvref_t<decltype(self)>;
    detail::i2c_failed<bus::tx_trigger> = not r;
    detail::i2c_error<bus::tx_trigger>  = r.error_or(Error::bus);
    async::run_triggers<bus::tx_trigger>();
  }
};

} // namespace erworks::hal

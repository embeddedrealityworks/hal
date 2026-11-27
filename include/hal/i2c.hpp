#pragma once

// I2C controller interface. The platform bus implements one primitive and
// gets the rest from i2c_base:
//
//   template <auto G, hal::i2c_config C>
//   struct i2c : hal::i2c_base {           // stm32hal
//     // tx, then a repeated start and rx; either may be empty, both empty
//     // only addresses the device.
//     auto transfer(std::uint8_t addr, std::span<std::uint8_t const> tx,
//                   std::span<std::uint8_t> rx, hal::milliseconds timeout) const
//       -> hal::result<>;
//   };
//   auto id = bus.read_reg(0x48, 0x0F, 10 * ms);   // hal::result<std::uint8_t>
//
// Addresses are 7-bit. A NACK is Error::nack, a lost bus Error::arbitration.
//
// A bus with interrupts also implements begin_write(addr, tx), which starts a
// write that its ISRs finish with complete_write(r), and names an async
// trigger (tx_trigger). It then gets async_write(), a sender that completes
// from those interrupts, with the bus error as its error.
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

struct i2c_config {
  hertz_t speed = 100'000 * mp_units::si::hertz; // up to 400 kHz
};

template <typename T>
concept i2c_bus = requires(T const &b, std::uint8_t addr,
                           std::span<std::uint8_t const> tx,
                           std::span<std::uint8_t> rx, milliseconds t) {
  { b.transfer(addr, tx, rx, t) } -> std::same_as<result<>>;
};

template <typename T>
concept irq_i2c_bus = i2c_bus<T> and requires(T const &b, std::uint8_t addr,
                                              std::span<std::uint8_t const> tx) {
  b.begin_write(addr, tx);
  T::tx_trigger;
};

namespace detail {
  // How the last async_write ended, per bus, by trigger name. Not a
  // result<>: GCC 14 put that, keyed by a ct_string, in .rodata.
  template <stdx::ct_string Trigger>
  inline bool i2c_failed{};
  template <stdx::ct_string Trigger>
  inline Error i2c_error{};
} // namespace detail

struct i2c_base {
  auto write(this i2c_bus auto const &self, std::uint8_t addr,
             std::span<std::uint8_t const> tx, milliseconds timeout)
    -> result<> {
    return self.transfer(addr, tx, {}, timeout);
  }

  auto read(this i2c_bus auto const &self, std::uint8_t addr,
            std::span<std::uint8_t> rx, milliseconds timeout) -> result<> {
    return self.transfer(addr, {}, rx, timeout);
  }

  auto write_read(this i2c_bus auto const &self, std::uint8_t addr,
                  std::span<std::uint8_t const> tx, std::span<std::uint8_t> rx,
                  milliseconds timeout) -> result<> {
    return self.transfer(addr, tx, rx, timeout);
  }

  // Whether a device answers (ACKs) at addr.
  auto probe(this i2c_bus auto const &self, std::uint8_t addr,
             milliseconds timeout) -> result<> {
    return self.transfer(addr, {}, {}, timeout);
  }

  // One-byte register address, one-byte value: most sensors and expanders.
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

  auto write_reg(this i2c_bus auto const &self, std::uint8_t addr,
                 std::uint8_t reg, std::uint8_t value, milliseconds timeout)
    -> result<> {
    std::array<std::uint8_t, 2> const tx{reg, value};
    return self.transfer(addr, tx, {}, timeout);
  }

  // Completes, in the bus ISR, after the STOP; one write at a time, and no
  // polled transfer meanwhile. tx must outlive it.
  // shortcut: no timeout, a device holding SCL low stalls it; add a deadline
  // from the tick when an image needs to recover from that.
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

  // For the bus ISRs: the end of the write begin_write started.
  void complete_write(this irq_i2c_bus auto const &self, result<> r) {
    using bus = std::remove_cvref_t<decltype(self)>;
    detail::i2c_failed<bus::tx_trigger> = not r;
    detail::i2c_error<bus::tx_trigger>  = r.error_or(Error::bus);
    async::run_triggers<bus::tx_trigger>();
  }
};

} // namespace erworks::hal

#pragma once

// Serial (UART) interface. The platform port implements three primitives and
// gets write() and read() from serial_base, with a timeout for the whole call
// on the platform clock:
//
//   template <auto G, hal::serial_config C>
//   struct usart : hal::serial_base<hal::clock> {   // stm32hal
//     auto try_put(std::uint8_t) const -> bool;      // false: TX register full
//     auto flushed() const -> bool;                  // last stop bit sent
//     auto try_get() const -> hal::result<std::optional<std::uint8_t>>;
//   };
//   auto r = vcp.write(std::string_view{"tick\r\n"}, 10 * ms);
#include <hal/error.hpp>
#include <hal/time.hpp>
#include <hal/units.hpp>

#include <concepts>
#include <cstdint>
#include <optional>
#include <ranges>
#include <span>

namespace erworks::hal {

struct serial_config {
  hertz_t baud = 115'200 * mp_units::si::hertz; // 8N1
};

template <typename T>
concept serial_port = requires(T const &p, std::uint8_t b) {
  { p.try_put(b) } -> std::same_as<bool>;
  { p.flushed() } -> std::same_as<bool>;
  { p.try_get() } -> std::same_as<result<std::optional<std::uint8_t>>>;
};

template <monotonic_clock Clock>
struct serial_base {
  // Bytes or chars; done when the last stop bit has left.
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

  // Fills rx, or stops at the first line error (overrun, framing, noise).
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
};

} // namespace erworks::hal

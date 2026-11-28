#pragma once

// Timer interfaces, one timer instance in one role:
//
//   template <auto G, hal::pwm_config C>
//   struct pwm {                                   // stm32hal: TIMx channels
//     static void init();                          // C.frequency, outputs off
//     static void duty(unsigned channel, std::uint16_t permille); // 0 to 1000
//   };
//   template <auto G, unsigned Channel>
//   struct capture {                               // input capture
//     static void init();
//     // The last full period and high time; none in time: Error::timeout.
//     static auto read(hal::milliseconds) -> hal::result<hal::pulse>;
//   };
//   template <auto G, hal::hertz_t Rate>
//   struct periodic {                              // update event
//     static void start();
//     static auto wait(hal::milliseconds) -> hal::result<>; // next tick
//   };
//
// The pins are the app's (alternate function). An interrupt-driven tick
// (async sender) follows the serial pattern once a user needs it.
#include <hal/error.hpp>
#include <hal/time.hpp>
#include <hal/units.hpp>

#include <concepts>
#include <cstdint>

namespace erworks::hal {

struct pwm_config {
  hertz_t frequency = 1'000 * mp_units::si::hertz;
  bool    inverted  = false; // active low outputs
};

// Microseconds; width is the high time.
struct pulse {
  std::uint32_t period_us = 0;
  std::uint32_t width_us  = 0;

  friend constexpr auto operator==(pulse const &, pulse const &) -> bool = default;
};

template <typename T>
concept pwm_output = requires(T const &p, unsigned channel, std::uint16_t permille) {
  { p.init() } -> std::same_as<void>;
  { p.duty(channel, permille) } -> std::same_as<void>;
};

template <typename T>
concept pulse_capture = requires(T const &c, milliseconds t) {
  { c.init() } -> std::same_as<void>;
  { c.read(t) } -> std::same_as<result<pulse>>;
};

template <typename T>
concept periodic_timer = requires(T const &p, milliseconds t) {
  { p.start() } -> std::same_as<void>;
  { p.wait(t) } -> std::same_as<result<>>;
};

} // namespace erworks::hal

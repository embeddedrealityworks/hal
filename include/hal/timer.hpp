#pragma once

/// @defgroup timer Timers
/// Timer interfaces, one timer instance in one role:
///
/// @code
/// template <auto G, hal::pwm_config C>
/// struct pwm {                                   // stm32hal: TIMx channels
///   static void init();                          // C.frequency, outputs off
///   static void duty(unsigned channel, std::uint16_t permille); // 0 to 1000
/// };
/// template <auto G, unsigned Channel>
/// struct capture {                               // input capture
///   static void init();
///   // The last full period and high time; none in time: Error::timeout.
///   static auto read(hal::milliseconds) -> hal::result<hal::pulse>;
/// };
/// template <auto G, hal::hertz Rate>
/// struct periodic {                              // update event
///   static void start();
///   static auto wait(hal::milliseconds) -> hal::result<>; // next tick
/// };
/// template <auto G, hal::encoder_config C>
/// struct encoder {                               // encoder mode (TIM, LPTIM)
///   static void init();
///   static auto count() -> std::int32_t;         // edges since reset, signed
///   static void reset();
/// };
/// template <auto G, hal::complementary_config C>
/// struct bridge : pwm<G, ...> {                  // advanced timers (TIM1/8, HRTIM)
///   static void outputs(bool on);                // MOE: both sides on, or all off
/// };
/// template <auto G, unsigned Channel>
/// struct one_pulse {                             // one pulse mode
///   static void init(std::uint32_t width_us);
///   static void fire();                          // or from a trigger input
/// };
/// @endcode
///
/// The pins are the app's (alternate function). An interrupt-driven tick
/// (async sender) follows the serial pattern once a user needs it.
#include <hal/error.hpp>
#include <hal/time.hpp>
#include <hal/units.hpp>

#include <concepts>
#include <cstdint>

namespace erworks::hal {
/// @addtogroup timer
/// @{

/// PWM settings.
struct pwm_config {
  hertz frequency = 1'000 * mp_units::si::hertz; ///< PWM frequency.
  bool    inverted  = false;                       ///< Active low outputs.
};

/// Quadrature encoder settings.
struct encoder_config {
  bool         inverted = false; ///< Count the other way.
  std::uint8_t filter   = 0;     ///< Input filter, the timer's 0 to 15.
};

/// Complementary PWM settings: a pwm_config with dead time between the high
/// and low sides.
struct complementary_config {
  hertz       frequency    = 20'000 * mp_units::si::hertz; ///< PWM frequency.
  std::uint16_t dead_time_ns = 500;                          ///< Both sides off this long.
};

/// A measured pulse train, in microseconds.
struct pulse {
  std::uint32_t period_us = 0; ///< Rising edge to rising edge.
  std::uint32_t width_us  = 0; ///< High time.

  /// Field by field.
  friend constexpr auto operator==(pulse const &, pulse const &) -> bool = default;
};

/// A PWM timer: `init()` and `duty(channel, permille)`, 0 to 1000.
/// @tparam T the timer type.
template <typename T>
concept pwm_output = requires(T const &p, unsigned channel, std::uint16_t permille) {
  { p.init() } -> std::same_as<void>;
  { p.duty(channel, permille) } -> std::same_as<void>;
};

/// An input capture: `init()` and `read(timeout)`, the last full period.
/// @tparam T the capture type.
template <typename T>
concept pulse_capture = requires(T const &c, milliseconds t) {
  { c.init() } -> std::same_as<void>;
  { c.read(t) } -> std::same_as<result<pulse>>;
};

/// A periodic timer: `start()` and `wait(timeout)` for the next tick.
/// @tparam T the timer type.
template <typename T>
concept periodic_timer = requires(T const &p, milliseconds t) {
  { p.start() } -> std::same_as<void>;
  { p.wait(t) } -> std::same_as<result<>>;
};

/// A quadrature encoder: `init()`, `count()` (4 per detent on most rotary
/// encoders), `reset()`.
/// @tparam T the encoder type.
template <typename T>
concept quadrature_encoder = requires(T const &e) {
  { e.init() } -> std::same_as<void>;
  { e.count() } -> std::same_as<std::int32_t>;
  { e.reset() } -> std::same_as<void>;
};

/// Complementary PWM (half bridges, motors): a pwm_output that also has
/// `outputs(on)`, the master output enable (and the break input's target).
/// @tparam T the timer type.
template <typename T>
concept complementary_pwm = pwm_output<T> && requires(T const &p, bool on) {
  { p.outputs(on) } -> std::same_as<void>;
};

/// One pulse: `init(width_us)`, then `fire()` for each pulse.
/// @tparam T the timer type.
template <typename T>
concept one_pulse = requires(T const &p, std::uint32_t width_us) {
  { p.init(width_us) } -> std::same_as<void>;
  { p.fire() } -> std::same_as<void>;
};

/// @}
} // namespace erworks::hal

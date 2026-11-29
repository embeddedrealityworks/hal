#pragma once

/// @file
/// Pin interrupt interface: an edge on one pin, waited for blocking now and
/// as an async trigger (the serial tx_trigger pattern) once a user needs it.
///
/// @code
/// template <auto Pin, hal::Edge E>
/// struct pin_irq {                                  // stm32hal: EXTI line
///   static void enable();                           // clears a stale edge
///   static void disable();
///   static auto wait(hal::milliseconds) -> hal::result<>; // next edge
/// };
/// @endcode
#include <hal/error.hpp>
#include <hal/time.hpp>

#include <concepts>
#include <cstdint>

namespace erworks::hal {

/// Which pin transitions trigger.
enum class Edge : std::uint8_t { rising, falling, both };

/// A pin interrupt: `enable()`, `disable()` and `wait(timeout)` for the next edge.
/// @tparam T the interrupt type.
template <typename T>
concept pin_interrupt = requires(T const &i, milliseconds t) {
  { i.enable() } -> std::same_as<void>;
  { i.disable() } -> std::same_as<void>;
  { i.wait(t) } -> std::same_as<result<>>;
};

} // namespace erworks::hal

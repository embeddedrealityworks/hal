#pragma once

/// @defgroup exti Pin interrupt, polled
/// Pin interrupt interface: an edge on one pin, waited for blocking. For a
/// handler on each edge, extend `gpio_changed` (gpio.hpp).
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
#include <hal/gpio.hpp>
#include <hal/time.hpp>

#include <concepts>
#include <cstdint>

namespace erworks::hal {
/// @addtogroup exti
/// @{

/// A pin interrupt: `enable()`, `disable()` and `wait(timeout)` for the next
/// edge.
/// @tparam T the interrupt type.
template <typename T>
concept pin_interrupt = requires(T const &i, milliseconds t) {
  { i.enable() } -> std::same_as<void>;
  { i.disable() } -> std::same_as<void>;
  { i.wait(t) } -> std::same_as<result<>>;
};

/// @}
} // namespace erworks::hal

#pragma once

/// @defgroup gpio GPIO
/// GPIO pin interface. All calls finish immediately.
#include <nexus/callback.hpp>

#include <concepts>
#include <cstdint>

namespace erworks::hal {
/// @addtogroup gpio
/// @{

/// The electrical level of a pin.
enum class Level : std::uint8_t { low, high };

/// Input bias.
enum class Pull : std::uint8_t { none, up, down };

/// Output stage: driven both ways, or only low.
enum class Drive : std::uint8_t { push_pull, open_drain };

/// The edges that raise a pin interrupt.
enum class Edge : std::uint8_t { none, rising, falling, both };

/// Input pin settings.
struct gpio_input_config {
  Pull pull      = Pull::none;
  Edge interrupt = Edge::none; ///< Edges that call `gpio_changed`.
};

/// Output pin settings.
struct gpio_output_config {
  Drive drive   = Drive::push_pull;
  Level initial = Level::low; ///< Driven from the moment it is an output.
};

/// A platform pin that can be read. `read_impl()` returns the level on the pin.
template <typename T>
concept gpio_input_driver = requires(T &pin) {
  { pin.read_impl() } -> std::same_as<Level>;
};

/// A platform pin that can be driven. `write_impl(level)` drives the pin, and
/// `driven_impl()` returns the level it was last told to drive.
template <typename T>
concept gpio_output_driver = requires(T &pin, Level level) {
  { pin.write_impl(level) } -> std::same_as<void>;
  { pin.driven_impl() } -> std::same_as<Level>;
};

/// The service a pin calls, in interrupt context, on each configured edge.
/// @tparam Pin the platform pin type.
template <typename Pin>
struct gpio_changed : callback::service<> {};

/// Base of a platform pin. A pin has the calls its hooks allow: an input can be
/// read, an output can be written and toggled, and a pin may be both.
struct gpio {
  /// The level on the pin.
  [[nodiscard]] auto read(this gpio_input_driver auto &self) -> Level {
    return self.read_impl();
  }

  /// Drives the pin. An open-drain pin is released by `Level::high`.
  auto write(this gpio_output_driver auto &self, Level level) -> void {
    self.write_impl(level);
  }

  /// Drives the opposite level.
  auto toggle(this gpio_output_driver auto &self) -> void {
    // Not read(): another device may hold an open-drain pin low.
    self.write_impl(self.driven_impl() == Level::high ? Level::low
                                                      : Level::high);
  }
};

/// @}
} // namespace erworks::hal

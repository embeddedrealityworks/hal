#pragma once

/// @file
/// GPIO interface. The pattern every hal interface follows:
/// @code
/// - concepts name the primitives a platform implements,
/// - a CRTP base builds the rest from them through deducing this, so the
///   platform type derives from it with no template argument:
///
///   struct pin : hal::pin_base {        // stm32hal, picohal
///     void write(bool high) const;      // drive the pin
///     bool driven() const;              // the level it drives
///     bool read() const;                // the level on the pin
///   };
/// @endcode
#include <concepts>
#include <cstdint>

namespace erworks::hal {

/// Input bias. In the order of the STM32 v2 register encodings, which use them as is.
enum class Pull : std::uint8_t { none, up, down };
/// Output stage: driven both ways, or only low.
enum class Drive : std::uint8_t { push_pull, open_drain };
/// Output slew rate.
enum class Speed : std::uint8_t { low, medium, high };

/// A pin that can be read.
/// @tparam T the pin type.
template <typename T>
concept input_pin = requires(T const &p) {
  { p.read() } -> std::same_as<bool>;
};

/// A pin that can be driven: `write(level)` and `driven()`, the level it drives.
/// @tparam T the pin type.
template <typename T>
concept output_pin = requires(T const &p, bool high) {
  { p.write(high) } -> std::same_as<void>;
  { p.driven() } -> std::same_as<bool>;
};

/// Adds toggle() to a platform pin (an output_pin that derives from it).
struct pin_base {
  /// Drives the opposite of driven(). From driven(), not read(): an open-drain
  /// pin held low by another device would otherwise never toggle back.
  /// @param self the platform object (deducing this).
  void toggle(this output_pin auto const &self) { self.write(!self.driven()); }
};

} // namespace erworks::hal

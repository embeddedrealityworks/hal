#pragma once

/// @defgroup analog Analog
/// On-chip analog front end: comparators, op-amps and the voltage reference.
///
/// @code
/// template <auto G, unsigned N, hal::comparator_config C>
/// struct comparator {                 // stm32hal: comparator N of COMP (every family with one)
///   static void init();
///   static auto output() -> bool;     // plus input above minus input
/// };
/// template <auto G, unsigned N, hal::opamp_config C>
/// struct opamp {                      // stm32hal: op-amp N of OPAMP (every family with one)
///   static void init();
/// };
/// template <auto G, hal::vref_config C>
/// struct vref {                       // stm32hal: VREFBUF
///   static auto init() -> hal::result<>; // buffer on, VREF+ driven; Error::timeout: never ready
///   static void off();                   // VREF+ high impedance, for an external reference
/// };
/// @endcode
///
/// Inputs and outputs are pins in analog mode, set by the app; the input
/// choice is a platform number from the reference manual's mux table.
#include <hal/error.hpp>

#include <concepts>
#include <cstdint>

namespace erworks::hal {
/// @addtogroup analog
/// @{

/// Comparator settings.
struct comparator_config {
  std::uint8_t plus     = 0;     ///< Plus input: a mux selection from the reference manual.
  std::uint8_t minus    = 0;     ///< Minus input: a mux selection.
  bool         inverted = false; ///< Output inverted.
};

/// How the op-amp is wired: unity follower, internal gain (PGA), or external feedback.
enum class OpampMode : std::uint8_t { follower, pga, external };

/// Op-amp settings.
struct opamp_config {
  OpampMode    mode  = OpampMode::follower; ///< Wiring.
  std::uint8_t gain  = 2;                   ///< PGA gain: 2, 4, 8 or 16.
  std::uint8_t plus  = 0;                   ///< Plus input: a mux selection.
};

/// A comparator: `init()`, and `output()`, true while plus is above minus.
/// @tparam T the comparator type.
template <typename T>
concept analog_comparator = requires(T const &c) {
  { c.init() } -> std::same_as<void>;
  { c.output() } -> std::same_as<bool>;
};

/// Voltage reference buffer settings.
struct vref_config {
  std::uint8_t scale = 0; ///< The output voltage: a scale number from the reference manual (VRS).
};

/// An op-amp: `init()` and it runs.
/// @tparam T the op-amp type.
template <typename T>
concept analog_opamp = requires(T const &o) {
  { o.init() } -> std::same_as<void>;
};

/// A voltage reference: `init()` drives VREF+ once ready, `off()` releases it.
/// @tparam T the reference type.
template <typename T>
concept voltage_reference = requires(T const &r) {
  { r.init() } -> std::same_as<result<>>;
  { r.off() } -> std::same_as<void>;
};

/// @}
} // namespace erworks::hal

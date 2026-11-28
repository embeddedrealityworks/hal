#pragma once

// On-chip analog front end: comparators and op-amps (F3, G4, L4).
//
//   template <auto G, hal::comparator_config C>
//   struct comparator {                 // stm32hal: COMPx
//     static void init();
//     static auto output() -> bool;     // plus input above minus input
//   };
//   template <auto G, hal::opamp_config C>
//   struct opamp {                      // stm32hal: OPAMPx
//     static void init();
//   };
//
// Inputs and outputs are pins in analog mode, set by the app; the input
// choice is a platform number from the reference manual's mux table.
#include <concepts>
#include <cstdint>

namespace erworks::hal {

struct comparator_config {
  std::uint8_t plus     = 0; // input mux selections
  std::uint8_t minus    = 0;
  bool         inverted = false;
};

enum class OpampMode : std::uint8_t { follower, pga, external };

struct opamp_config {
  OpampMode    mode  = OpampMode::follower;
  std::uint8_t gain  = 2; // pga: 2, 4, 8 or 16
  std::uint8_t plus  = 0; // input mux selection
};

template <typename T>
concept analog_comparator = requires(T const &c) {
  { c.init() } -> std::same_as<void>;
  { c.output() } -> std::same_as<bool>;
};

template <typename T>
concept analog_opamp = requires(T const &o) {
  { o.init() } -> std::same_as<void>;
};

} // namespace erworks::hal

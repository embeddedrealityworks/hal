#pragma once

// Frequencies in configuration: .speed = 400 * kHz (using namespace
// erworks::hal::units).
#include <mp-units/systems/si.h>

#include <cstdint>

namespace erworks::hal {

using hertz_t = mp_units::quantity<mp_units::si::hertz, std::uint32_t>;

template <hertz_t F>
constexpr std::uint32_t hz = F.numerical_value_in(mp_units::si::hertz);

namespace units {
  using namespace mp_units::si::unit_symbols; // Hz, kHz, MHz
} // namespace units

} // namespace erworks::hal

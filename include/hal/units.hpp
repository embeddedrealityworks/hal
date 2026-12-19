#pragma once

/// @file
/// Quantity types used in configurations.
#include <mp-units/systems/si.h>

#include <cstdint>

namespace erworks::hal {

/// A frequency in whole hertz.
using hertz = mp_units::quantity<mp_units::si::hertz, std::uint32_t>;

} // namespace erworks::hal

#pragma once

/// @defgroup units Units
/// Quantity types used in configurations.
#include <mp-units/systems/si.h>

#include <cstdint>

namespace erworks::hal {
/// @addtogroup units
/// @{

/// A frequency in whole hertz.
using hertz = mp_units::quantity<mp_units::si::hertz, std::uint32_t>;

/// @}
} // namespace erworks::hal

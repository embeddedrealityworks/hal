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

/// A voltage in whole millivolts.
using millivolts =
  mp_units::quantity<mp_units::si::milli<mp_units::si::volt>, std::uint32_t>;

/// F as a plain number of hertz, for compile-time arithmetic.
template <hertz F>
constexpr std::uint32_t hz = F.numerical_value_in(mp_units::si::hertz);

/// Unit symbols (`Hz`, `kHz`, `mV`, `ms`...), for
/// `using namespace erworks::hal::units`.
namespace units {
  using namespace mp_units::si::unit_symbols;
} // namespace units

/// @}
} // namespace erworks::hal

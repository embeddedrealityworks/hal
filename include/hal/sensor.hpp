#pragma once

/// @defgroup sensor Sensors
/// Sensors, one concept per quantity, results in mp-units integer
/// quantities. A chip that measures several things (BME280: temperature,
/// pressure, humidity; LSM303AGR: acceleration and magnetic field)
/// satisfies several concepts, since each has its own function name.
///
/// @code
/// struct bme280 {                                   // devices, on I2C or SPI
///   static auto init() -> async::sender auto;
///   static auto temperature() -> async::sender auto; // completes with millicelsius
///   static auto pressure() -> async::sender auto;    // pascals
///   static auto humidity() -> async::sender auto;    // permille_rh
/// };
/// @endcode
///
/// Each function returns a sender that completes with the quantity or fails with an
/// Error.
///
/// The MCU's own temperature sensor is a temperature_sensor too (adc.hpp).
#include <hal/error.hpp>

#include <mp-units/systems/si.h>

#include <async/completion_tags.hpp>
#include <async/concepts.hpp>

#include <concepts>
#include <cstdint>

namespace erworks::hal {
/// @addtogroup sensor
/// @{

/// Temperature in thousandths of a degree Celsius, as a difference from 0 °C
/// (make one with `mp_units::delta<si::milli<si::degree_Celsius>>(21500)`).
using millicelsius = mp_units::quantity<mp_units::si::milli<mp_units::si::degree_Celsius>,
                                        std::int32_t>;
/// Pressure in pascals.
using pascals = mp_units::quantity<mp_units::si::pascal, std::uint32_t>;
/// Relative humidity in tenths of a percent, 0 to 1000.
using permille_rh = std::uint16_t;
/// Acceleration in mm/s².
using mm_per_s2 =
  mp_units::quantity<mp_units::si::milli<mp_units::si::metre> /
                       (mp_units::si::second * mp_units::si::second),
                     std::int32_t>;
/// Angular rate in thousandths of a degree per second.
using mdeg_per_s =
  mp_units::quantity<mp_units::si::milli<mp_units::si::degree> / mp_units::si::second,
                     std::int32_t>;
/// Magnetic flux density in nanotesla.
using nanotesla = mp_units::quantity<mp_units::si::nano<mp_units::si::tesla>, std::int32_t>;
/// Illuminance in lux.
using lux = mp_units::quantity<mp_units::si::lux, std::uint32_t>;

/// Three axes of one quantity, in the chip's frame.
/// @tparam Q the quantity type.
template <typename Q>
struct vec3 {
  Q x{}; ///< X axis.
  Q y{}; ///< Y axis.
  Q z{}; ///< Z axis.

  /// Axis by axis.
  friend constexpr auto operator==(vec3 const &, vec3 const &) -> bool = default;
};

/// `temperature()`.
/// @tparam T the sensor type.
template <typename T>
concept temperature_sensor = requires(T const &s) {
  { s.temperature() } -> async::sender_of<async::set_value_t(millicelsius)>;
};

/// `pressure()`.
/// @tparam T the sensor type.
template <typename T>
concept pressure_sensor = requires(T const &s) {
  { s.pressure() } -> async::sender_of<async::set_value_t(pascals)>;
};

/// `humidity()`, relative.
/// @tparam T the sensor type.
template <typename T>
concept humidity_sensor = requires(T const &s) {
  { s.humidity() } -> async::sender_of<async::set_value_t(permille_rh)>;
};

/// `acceleration()`, three axes, gravity included.
/// @tparam T the sensor type.
template <typename T>
concept accelerometer = requires(T const &s) {
  { s.acceleration() } -> async::sender_of<async::set_value_t(vec3<mm_per_s2>)>;
};

/// `angular_rate()`, three axes.
/// @tparam T the sensor type.
template <typename T>
concept gyroscope = requires(T const &s) {
  { s.angular_rate() } -> async::sender_of<async::set_value_t(vec3<mdeg_per_s>)>;
};

/// `magnetic_field()`, three axes.
/// @tparam T the sensor type.
template <typename T>
concept magnetometer = requires(T const &s) {
  { s.magnetic_field() } -> async::sender_of<async::set_value_t(vec3<nanotesla>)>;
};

/// `illuminance()`.
/// @tparam T the sensor type.
template <typename T>
concept light_sensor = requires(T const &s) {
  { s.illuminance() } -> async::sender_of<async::set_value_t(lux)>;
};

/// @}
} // namespace erworks::hal

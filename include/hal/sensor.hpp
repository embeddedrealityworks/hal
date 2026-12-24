#pragma once

/// @defgroup sensor Sensors
/// Sensors, one concept per quantity, results in mp-units integer
/// quantities. A chip that measures several things (BME280: temperature,
/// pressure, humidity; LSM303AGR: acceleration and magnetic field)
/// satisfies several concepts, since each has its own function name.
///
/// @code
/// struct bme280 {                                   // devices, on I2C or SPI
///   static auto init(hal::milliseconds) -> hal::result<>;
///   static auto temperature(hal::milliseconds) -> hal::result<hal::millicelsius>;
///   static auto pressure(hal::milliseconds) -> hal::result<hal::pascals>;
///   static auto humidity(hal::milliseconds) -> hal::result<hal::permille_rh>;
/// };
/// @endcode
///
/// The MCU's own temperature sensor is a temperature_sensor too (adc.hpp).
#include <hal/error.hpp>
#include <hal/time.hpp>

#include <mp-units/systems/si.h>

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

/// `temperature(t)`.
/// @tparam T the sensor type.
template <typename T>
concept temperature_sensor = requires(T const &s, milliseconds t) {
  { s.temperature(t) } -> std::same_as<result<millicelsius>>;
};

/// `pressure(t)`.
/// @tparam T the sensor type.
template <typename T>
concept pressure_sensor = requires(T const &s, milliseconds t) {
  { s.pressure(t) } -> std::same_as<result<pascals>>;
};

/// `humidity(t)`, relative.
/// @tparam T the sensor type.
template <typename T>
concept humidity_sensor = requires(T const &s, milliseconds t) {
  { s.humidity(t) } -> std::same_as<result<permille_rh>>;
};

/// `acceleration(t)`, three axes, gravity included.
/// @tparam T the sensor type.
template <typename T>
concept accelerometer = requires(T const &s, milliseconds t) {
  { s.acceleration(t) } -> std::same_as<result<vec3<mm_per_s2>>>;
};

/// `angular_rate(t)`, three axes.
/// @tparam T the sensor type.
template <typename T>
concept gyroscope = requires(T const &s, milliseconds t) {
  { s.angular_rate(t) } -> std::same_as<result<vec3<mdeg_per_s>>>;
};

/// `magnetic_field(t)`, three axes.
/// @tparam T the sensor type.
template <typename T>
concept magnetometer = requires(T const &s, milliseconds t) {
  { s.magnetic_field(t) } -> std::same_as<result<vec3<nanotesla>>>;
};

/// `illuminance(t)`.
/// @tparam T the sensor type.
template <typename T>
concept light_sensor = requires(T const &s, milliseconds t) {
  { s.illuminance(t) } -> std::same_as<result<lux>>;
};

/// @}
} // namespace erworks::hal

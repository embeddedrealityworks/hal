#pragma once

/// @defgroup i3c I3C
/// I3C controller (H5, U3, N6): dynamic address assignment, private transfers,
/// common command codes (CCC) and in-band interrupts. Legacy I2C devices on
/// the same bus keep using i2c.hpp.
///
/// @code
/// struct i3c { // stm32hal: I3C
///   // ENTDAA: devices found
///   static auto assign(hal::milliseconds) -> hal::result<std::uint8_t>;
///   static auto transfer(std::uint8_t               addr,
///                        std::span<std::byte const> tx,
///                        std::span<std::byte>       rx,
///                        hal::milliseconds) -> hal::result<>;
///   static auto ccc(std::uint8_t         code,
///                   std::uint8_t         addr,
///                   std::span<std::byte> data,
///                   // addr 0x7E: broadcast
///                   hal::milliseconds) -> hal::result<>;
///   // who interrupted
///   static auto ibi(hal::milliseconds) -> hal::result<std::uint8_t>;
/// };
/// @endcode
#include <hal/error.hpp>
#include <hal/time.hpp>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>

namespace erworks::hal {
/// @addtogroup i3c
/// @{

/// An I3C controller: `assign(t)`, `transfer(addr, tx, rx, t)`,
/// `ccc(code, addr, data, t)`, `ibi(t)`.
/// @tparam T the bus type.
template <typename T>
concept i3c_bus = requires(T const                   &b,
                           std::uint8_t               a,
                           std::span<std::byte const> tx,
                           std::span<std::byte>       rx,
                           milliseconds               t) {
  { b.assign(t) } -> std::same_as<result<std::uint8_t>>;
  { b.transfer(a, tx, rx, t) } -> std::same_as<result<>>;
  { b.ccc(a, a, rx, t) } -> std::same_as<result<>>;
  { b.ibi(t) } -> std::same_as<result<std::uint8_t>>;
};

/// @}
} // namespace erworks::hal

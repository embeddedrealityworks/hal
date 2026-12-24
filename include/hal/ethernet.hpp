#pragma once

/// @defgroup ethernet Ethernet
/// Ethernet: a MAC moving whole frames, and MDIO to talk to the PHY. The
/// on-chip ETH MAC (F107, F4x7, F7, H7) and SPI MACs (ENC28J60) share
/// ethernet_mac, so a TCP/IP stack (lwIP, or ours) runs on either.
///
/// @code
/// // stm32hal: ETH + DMA descriptors
/// struct eth {
///   static auto init(hal::mac_address const &, hal::milliseconds)
///     -> hal::result<>;
///   static auto link() -> bool; // from the PHY
///   static auto send(std::span<std::byte const>, hal::milliseconds)
///     -> hal::result<>;
///   static auto receive(std::span<std::byte>, hal::milliseconds)
///     -> hal::result<std::size_t>;
/// };
/// @endcode
///
/// The other end of MDIO: an MCU acting as a PHY-like device that an
/// external MDIO master (an Ethernet switch, an FPGA) reads and writes.
///
/// @code
/// // stm32hal: MDIOS (F7, H7, N6)
/// struct mdios {
///   static void init(std::uint8_t port_address);
///   // what the master reads
///   static void set(std::uint8_t reg, std::uint16_t);
///   // what the master wrote
///   static auto get(std::uint8_t reg) -> std::uint16_t;
///   // registers written since last asked
///   static auto written() -> std::uint32_t;
///   // registers read since last asked
///   static auto fetched() -> std::uint32_t;
/// };
/// @endcode
///
/// shortcut: chips with their own TCP/IP (W5500) need a socket concept; it
/// gets designed with the network stack, not here.
#include <hal/error.hpp>
#include <hal/time.hpp>

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>

namespace erworks::hal {
/// @addtogroup ethernet
/// @{

/// A 48-bit MAC address, first byte first.
using mac_address = std::array<std::uint8_t, 6>;

/// A MAC: `init(address, t)`, `link()`, `send(frame, t)` (destination
/// address onwards, without FCS), `receive(buffer, t)` (the frame's length).
/// @tparam T the MAC type.
template <typename T>
concept ethernet_mac = requires(T const                   &m,
                                mac_address const         &a,
                                std::span<std::byte const> tx,
                                std::span<std::byte>       rx,
                                milliseconds               t) {
  { m.init(a, t) } -> std::same_as<result<>>;
  { m.link() } -> std::same_as<bool>;
  { m.send(tx, t) } -> std::same_as<result<>>;
  { m.receive(rx, t) } -> std::same_as<result<std::size_t>>;
};

/// MDIO (clause 22): `read(phy, reg, t)` and `write(phy, reg, value, t)`.
/// @tparam T the bus type.
template <typename T>
concept mdio_bus = requires(T const      &b,
                            std::uint8_t  phy,
                            std::uint8_t  reg,
                            std::uint16_t v,
                            milliseconds  t) {
  { b.read(phy, reg, t) } -> std::same_as<result<std::uint16_t>>;
  { b.write(phy, reg, v, t) } -> std::same_as<result<>>;
};

/// An MDIO target (clause 22): 32 registers an external master reads and
/// writes; `init(port)`, `set(reg, v)`, `get(reg)`, and bit masks of the
/// registers `written()` and `fetched()` since the last call.
/// @tparam T the target type.
template <typename T>
concept mdio_target = requires(T const &m, std::uint8_t a, std::uint16_t v) {
  { m.init(a) } -> std::same_as<void>;
  { m.set(a, v) } -> std::same_as<void>;
  { m.get(a) } -> std::same_as<std::uint16_t>;
  { m.written() } -> std::same_as<std::uint32_t>;
  { m.fetched() } -> std::same_as<std::uint32_t>;
};

/// @}
} // namespace erworks::hal

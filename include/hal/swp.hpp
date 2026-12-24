#pragma once

/// @defgroup swp SWP
/// Single Wire Protocol (ETSI TS 102 613) master: the link to a UICC/SIM's
/// contactless front end. Frames of 1 to 30 bytes; the hardware adds the
/// start and end of frame and the CRC.
///
/// @code
/// // stm32hal: SWPMI (L4, H7)
/// struct swp {
///   // transceiver, bus up
///   static auto activate(hal::milliseconds) -> hal::result<>;
///   static auto send(std::span<std::byte const>, hal::milliseconds)
///     -> hal::result<>;
///   // Error::crc: a bad frame
///   static auto receive(std::span<std::byte>, hal::milliseconds)
///     -> hal::result<std::size_t>;
///   static void deactivate();
/// };
/// @endcode
#include <hal/error.hpp>
#include <hal/time.hpp>

#include <concepts>
#include <cstddef>
#include <span>

namespace erworks::hal {
/// @addtogroup swp
/// @{

/// The most bytes in one SWP frame's payload.
inline constexpr std::size_t swp_frame_max = 30;

/// An SWP master: `activate(t)`, `send(frame, t)`, `receive(buffer, t)`,
/// `deactivate()`.
/// @tparam T the link type.
template <typename T>
concept swp_link = requires(T const                   &s,
                            std::span<std::byte const> tx,
                            std::span<std::byte>       rx,
                            milliseconds               t) {
  { s.activate(t) } -> std::same_as<result<>>;
  { s.send(tx, t) } -> std::same_as<result<>>;
  { s.receive(rx, t) } -> std::same_as<result<std::size_t>>;
  { s.deactivate() } -> std::same_as<void>;
};

/// @}
} // namespace erworks::hal

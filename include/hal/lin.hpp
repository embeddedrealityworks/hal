#pragma once

/// @defgroup lin LIN
/// LIN bus: the frame, its identifier parity and checksum (LIN 2.x, ISO
/// 17987), and what a commander gives. One commander asks for every frame; a
/// frame is a header (break, sync, protected identifier) and a response of 1
/// to 8 bytes and a checksum, sent by the commander or by a responder.
///
/// @code
/// using bus = hal::lin<mcu::usart1>;             // stm32hal
/// constexpr bus lin{};
/// lin.send({.id = 0x10, .size = 2, .data = {1, 2}});  // completes when sent
/// lin.request(0x11, 4) | hal::timeout_after(10 * ms); // a hal::lin_frame
/// @endcode
#include <hal/units.hpp>

#include <async/completion_tags.hpp>
#include <async/concepts.hpp>

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>

namespace erworks::hal {
/// @addtogroup lin
/// @{

/// One frame's identifier and response.
struct lin_frame {
  std::uint8_t                id   = 0; ///< 0 to 63, without its parity.
  std::uint8_t                size = 0; ///< Data bytes, 1 to 8.
  std::array<std::uint8_t, 8> data{};   ///< The first size count.

  /// Field by field, all 8 data bytes.
  friend constexpr auto operator==(lin_frame const &, lin_frame const &)
    -> bool = default;
};

/// Bus settings.
struct lin_config {
  hertz baud    = 19200 * mp_units::si::hertz; ///< At most 20 kbit/s.
  /// LIN 1.x: no checksum covers the identifier.
  bool  classic = false;
};

/// The identifier as it goes on the bus, its two parity bits on top.
/// @param id 0 to 63.
constexpr auto lin_protected_id(std::uint8_t id) -> std::uint8_t {
  auto const bit = [id](unsigned n) {
    return static_cast<unsigned>(id >> n) & 1U;
  };
  unsigned const p0 = bit(0) ^ bit(1) ^ bit(2) ^ bit(4);
  unsigned const p1 = bit(1) ^ bit(3) ^ bit(4) ^ bit(5) ^ 1U;
  return static_cast<std::uint8_t>((id & 0x3FU) | p0 << 6U | p1 << 7U);
}

/// A response's checksum: over the data and the protected identifier, or the
/// data alone (LIN 1.x, and always for the diagnostic identifiers 60 and up).
/// @param id 0 to 63.
/// @param data the response's bytes.
/// @param classic lin_config::classic.
constexpr auto lin_checksum(std::uint8_t                  id,
                            std::span<std::uint8_t const> data,
                            bool classic = false) -> std::uint8_t {
  unsigned sum = classic or id >= 60 ? 0U : lin_protected_id(id);
  for (auto const b : data) {
    sum += b;
    sum  = (sum & 0xFFU) + (sum >> 8U); // the carry goes back in
  }
  return static_cast<std::uint8_t>(~sum);
}

/// A LIN commander: `send(frame)` completes once the frame is on the bus,
/// `request(id, size)` with the frame a responder answered. A responder that
/// is not there never answers: put a hal::timeout_after on it.
/// @tparam T the bus type.
template <typename T>
concept lin_commander =
  requires(T const &bus, lin_frame f, std::uint8_t id, std::uint8_t size) {
    { bus.send(f) } -> async::sender_of<async::set_value_t()>;
    {
      bus.request(id, size)
    } -> async::sender_of<async::set_value_t(lin_frame)>;
  };

/// What a LIN responder does with the commander's headers, in interrupt
/// context: `requested(id)` gives the bytes to answer with (1 to 8; none: not
/// this responder's to send); `expected(id)` how many bytes to listen for (0:
/// not for this one); `received(frame)` gets them, checksum verified.
/// @tparam H the handler type.
template <typename H>
concept lin_handler = requires(std::uint8_t id, lin_frame const &f) {
  { H::requested(id) } -> std::same_as<std::span<std::uint8_t const>>;
  { H::expected(id) } -> std::convertible_to<std::size_t>;
  { H::received(f) } -> std::same_as<void>;
};

/// @}
} // namespace erworks::hal

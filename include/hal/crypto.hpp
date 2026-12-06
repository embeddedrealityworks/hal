#pragma once

/// @file
/// Crypto accelerators: AES (CRYP, AES, SAES) and hashing (HASH).
///
/// @code
/// struct aes {                                            // stm32hal
///   static auto key(std::span<std::byte const> k, hal::milliseconds) -> hal::result<>; // 16 or 32
///   static auto run(hal::aes_mode, bool encrypt, std::span<std::byte const, 16> iv,
///                   std::span<std::byte const> in, std::span<std::byte> out,
///                   hal::milliseconds) -> hal::result<>;
/// };
/// struct sha256 {
///   static void begin();
///   static auto update(std::span<std::byte const>, hal::milliseconds) -> hal::result<>;
///   static auto finish(hal::milliseconds) -> hal::result<std::array<std::byte, 32>>;
/// };
/// @endcode
///
/// shortcut: no GCM/CCM (needs tag handling), HMAC or PKA (RSA/ECC); add
/// them with a protocol that uses them (TLS, signed firmware).
#include <hal/error.hpp>
#include <hal/time.hpp>

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>

namespace erworks::hal {

/// Block cipher mode.
enum class aes_mode : std::uint8_t {
  ecb, ///< Each block alone (no iv).
  cbc, ///< Chained; in/out a multiple of 16 bytes.
  ctr, ///< Counter: a stream cipher, any length.
};

/// AES: `key(bytes, t)` then `run(mode, encrypt, iv, in, out, t)`.
/// @tparam T the cipher type.
template <typename T>
concept aes_cipher = requires(T const &c, aes_mode m, bool enc, std::span<std::byte const> k,
                              std::span<std::byte const, 16> iv, std::span<std::byte> out,
                              milliseconds t) {
  { c.key(k, t) } -> std::same_as<result<>>;
  { c.run(m, enc, iv, k, out, t) } -> std::same_as<result<>>;
};

/// SHA-256, fed in pieces: `begin()`, `update(bytes, t)`, `finish(t)`.
/// @tparam T the hash type.
template <typename T>
concept hash_unit = requires(T const &h, std::span<std::byte const> in, milliseconds t) {
  { h.begin() } -> std::same_as<void>;
  { h.update(in, t) } -> std::same_as<result<>>;
  { h.finish(t) } -> std::same_as<result<std::array<std::byte, 32>>>;
};

} // namespace erworks::hal

#pragma once

/// @defgroup crypto Crypto
/// Crypto accelerators: AES (CRYP, AES, SAES), hashing (HASH) and ECDSA
/// verification (PKA).
///
/// @code
/// struct aes { // stm32hal
///   // 16 or 32
///   static auto key(std::span<std::byte const> k, hal::milliseconds)
///     -> hal::result<>;
///   static auto run(hal::aes_mode,
///                   bool                           encrypt,
///                   std::span<std::byte const, 16> iv,
///                   std::span<std::byte const>     in,
///                   std::span<std::byte>           out,
///                   hal::milliseconds) -> hal::result<>;
/// };
///
/// struct sha256 {
///   static void begin();
///   static auto update(std::span<std::byte const>, hal::milliseconds)
///     -> hal::result<>;
///   static auto finish(hal::milliseconds)
///     -> hal::result<std::array<std::byte, 32>>;
/// };
///
/// struct ecdsa { // stm32hal: PKA
///   static auto init(hal::milliseconds) -> hal::result<>;
///   static auto verify(std::span<std::byte const, 32> hash,
///                      hal::p256_public_key const &,
///                      hal::p256_signature const &,
///                      hal::milliseconds) -> hal::result<bool>;
/// };
///
/// struct otfdec { // stm32hal: OTFDEC
///   // n: 0-3
///   static auto region(std::uint8_t n, hal::decrypt_region const &)
///     -> hal::result<>;
///   static void disable(std::uint8_t n);
/// };
/// @endcode
///
/// A decrypt region makes reads of an external memory-mapped flash range
/// come out decrypted (AES-CTR, on the fly), so firmware or assets can live
/// there encrypted.
///
/// ECDSA verifies a signature over NIST P-256 (signed firmware, TLS
/// certificates); all values big-endian, as in X.509 and SEC 1.
///
/// shortcut: no GCM/CCM (needs tag handling), HMAC, RSA or ECDSA signing;
/// add them with a protocol that uses them (TLS, signed firmware).
#include <hal/error.hpp>
#include <hal/time.hpp>

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>

namespace erworks::hal {
/// @addtogroup crypto
/// @{

/// Block cipher mode.
enum class aes_mode : std::uint8_t {
  ecb, ///< Each block alone (no iv).
  cbc, ///< Chained; in/out a multiple of 16 bytes.
  ctr, ///< Counter: a stream cipher, any length.
};

/// AES: `key(bytes, t)` then `run(mode, encrypt, iv, in, out, t)`.
/// @tparam T the cipher type.
template <typename T>
concept aes_cipher = requires(T const                       &c,
                              aes_mode                       m,
                              bool                           enc,
                              std::span<std::byte const>     k,
                              std::span<std::byte const, 16> iv,
                              std::span<std::byte>           out,
                              milliseconds                   t) {
  { c.key(k, t) } -> std::same_as<result<>>;
  { c.run(m, enc, iv, k, out, t) } -> std::same_as<result<>>;
};

/// SHA-256, fed in pieces: `begin()`, `update(bytes, t)`, `finish(t)`.
/// @tparam T the hash type.
template <typename T>
concept hash_unit =
  requires(T const &h, std::span<std::byte const> in, milliseconds t) {
    { h.begin() } -> std::same_as<void>;
    { h.update(in, t) } -> std::same_as<result<>>;
    { h.finish(t) } -> std::same_as<result<std::array<std::byte, 32>>>;
  };

/// A P-256 public key: the point (x, y), 32 big-endian bytes each.
struct p256_public_key {
  std::array<std::byte, 32> x{}; ///< X coordinate.
  std::array<std::byte, 32> y{}; ///< Y coordinate.
};

/// A P-256 ECDSA signature (r, s), 32 big-endian bytes each.
struct p256_signature {
  std::array<std::byte, 32> r{}; ///< r.
  std::array<std::byte, 32> s{}; ///< s.
};

/// One on-the-fly decryption region: the address range (inclusive, as mapped
/// on the bus), the 64-bit nonce and 16-bit version that seed the keystream,
/// and the 128-bit AES key. Words as ST's HAL takes them: key[0] is bits
/// 31:0, nonce[0] bits 31:0. lock locks the region's configuration and key
/// until reset.
struct decrypt_region {
  std::uint32_t                start{};   ///< First byte.
  std::uint32_t                end{};     ///< Last byte.
  std::array<std::uint32_t, 2> nonce{};   ///< Nonce.
  std::uint16_t                version{}; ///< Firmware version.
  std::array<std::uint32_t, 4> key{};     ///< AES-128 key.
  bool                         lock{};    ///< Lock until reset.
};

/// On-the-fly memory decryption: `region(n, r)` (Error::crc for a key the
/// unit did not take, Error::denied for a locked region), `disable(n)`.
/// @tparam T the decryptor type.
template <typename T>
concept memory_decryptor =
  requires(T const &d, std::uint8_t n, decrypt_region const &r) {
    { d.region(n, r) } -> std::same_as<result<>>;
    d.disable(n);
  };

/// ECDSA P-256 verification: `init(t)`, `verify(hash, key, signature, t)`;
/// true for a valid signature, false for any other.
/// @tparam T the verifier type.
template <typename T>
concept ecdsa_verifier = requires(T const                       &v,
                                  std::span<std::byte const, 32> h,
                                  p256_public_key const         &k,
                                  p256_signature const          &s,
                                  milliseconds                   t) {
  { v.init(t) } -> std::same_as<result<>>;
  { v.verify(h, k, s, t) } -> std::same_as<result<bool>>;
};

/// @}
} // namespace erworks::hal

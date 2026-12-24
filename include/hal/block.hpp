#pragma once

/// @defgroup block Block devices
/// Block device interface: 512-byte blocks by number (LBA). An SD card on
/// SDIO/SDMMC and one on SPI (devices) both implement it, so a file system
/// sits on either.
///
/// @code
/// struct sd_card {                            // stm32hal
///   static auto init() -> async::sender auto; // card identified
///   // 0 before init
///   static auto block_count() -> std::uint32_t;
///   static auto read(std::uint32_t lba, std::span<std::byte> blocks)
///     -> async::sender auto;
///   static auto write(std::uint32_t lba, std::span<std::byte const> blocks)
///     -> async::sender auto;
/// };
/// @endcode
///
/// Spans are whole blocks (a multiple of block_size) and must live until the
/// sender completes.
#include <hal/error.hpp>

#include <async/completion_tags.hpp>
#include <async/concepts.hpp>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>

namespace erworks::hal {
/// @addtogroup block
/// @{

/// Bytes per block.
inline constexpr std::size_t block_size = 512;

/// A block device: `init()`, `block_count()`, `read(lba, blocks)` and
/// `write(lba, blocks)`; spans are whole blocks.
/// @tparam T the device type.
template <typename T>
concept block_device = requires(T const                   &d,
                                std::uint32_t              lba,
                                std::span<std::byte>       rx,
                                std::span<std::byte const> tx) {
  { d.init() } -> async::sender_of<async::set_value_t()>;
  { d.block_count() } -> std::same_as<std::uint32_t>;
  { d.read(lba, rx) } -> async::sender_of<async::set_value_t()>;
  { d.write(lba, tx) } -> async::sender_of<async::set_value_t()>;
};

/// @}
} // namespace erworks::hal

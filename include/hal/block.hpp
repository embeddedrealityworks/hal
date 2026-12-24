#pragma once

/// @defgroup block Block devices
/// Block device interface: 512-byte blocks by number (LBA). An SD card on
/// SDIO/SDMMC and one on SPI (devices) both implement it, so a file system
/// sits on either.
///
/// @code
/// struct sd_card {                                                // stm32hal
///   static auto init(hal::milliseconds) -> hal::result<>;         // card identified
///   static auto block_count() -> std::uint32_t;                   // 0 before init
///   static auto read(std::uint32_t lba, std::span<std::byte> blocks,
///                    hal::milliseconds) -> hal::result<>;
///   static auto write(std::uint32_t lba, std::span<std::byte const> blocks,
///                     hal::milliseconds) -> hal::result<>;
/// };
/// @endcode
///
/// Spans are whole blocks (a multiple of block_size).
#include <hal/error.hpp>
#include <hal/time.hpp>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>

namespace erworks::hal {
/// @addtogroup block
/// @{

/// Bytes per block.
inline constexpr std::size_t block_size = 512;

/// A block device: `init(t)`, `block_count()`, `read(lba, blocks, t)` and
/// `write(lba, blocks, t)`; spans are whole blocks.
/// @tparam T the device type.
template <typename T>
concept block_device = requires(T const &d, std::uint32_t lba,
                                std::span<std::byte> rx,
                                std::span<std::byte const> tx, milliseconds t) {
  { d.init(t) } -> std::same_as<result<>>;
  { d.block_count() } -> std::same_as<std::uint32_t>;
  { d.read(lba, rx, t) } -> std::same_as<result<>>;
  { d.write(lba, tx, t) } -> std::same_as<result<>>;
};

/// @}
} // namespace erworks::hal

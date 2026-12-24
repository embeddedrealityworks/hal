#pragma once

/// @defgroup memory External memory
/// External memory interfaces. A memory-mapped bank (SRAM, NOR or PSRAM on
/// FSMC/FMC, SDRAM after its init sequence, QSPI/OCTOSPI flash in mapped mode)
/// is set up once and then read and written as plain memory at base():
///
/// @code
/// template <auto G, unsigned Bank, hal::memory_config C>
/// struct sram_bank {                                // stm32hal: FSMC/FMC
///   static auto init(hal::milliseconds) -> hal::result<>;
///   static auto base() -> std::byte *;
///   static constexpr std::size_t size = ...;
/// };
/// @endcode
///
/// NAND is not mapped: pages are read and programmed through commands.
///
/// @code
/// template <auto G, hal::nand_config C>
/// struct nand {
///   static auto init(hal::milliseconds) -> hal::result<>;
///   static auto read_page(std::uint32_t page,
///                         std::span<std::byte>,
///                         hal::milliseconds) -> hal::result<>;
///   static auto program_page(std::uint32_t page,
///                            std::span<std::byte const>,
///                            hal::milliseconds) -> hal::result<>;
///   static auto erase_block(std::uint32_t block, hal::milliseconds)
///     -> hal::result<>;
/// };
/// @endcode
///
/// The mapped banks are host-tested only (stm32hal FSMC/FMC); no board here
/// has the pins. shortcut: NAND guessed, no implementation yet.
#include <hal/error.hpp>
#include <hal/time.hpp>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>

namespace erworks::hal {
/// @addtogroup memory
/// @{

/// What sits on a memory bank.
enum class MemoryKind : std::uint8_t { sram, psram, nor, sdram };

/// Memory bank settings: bus width and timings, in nanoseconds (the platform
/// turns them into bus clocks).
struct memory_config {
  MemoryKind    kind           = MemoryKind::sram; ///< The memory type.
  std::uint8_t  width          = 16;               ///< Data bits: 8, 16 or 32.
  std::uint16_t address_setup  = 0;                ///< Address setup, ns.
  std::uint16_t data_setup     = 0; ///< Data setup, ns (SDRAM: tRCD).
  std::uint16_t bus_turnaround = 0; ///< Bus turnaround, ns (SDRAM: tRP).
  /// SDRAM only.
  std::uint8_t  cas_latency    = 2; ///< SDRAM: CAS latency, clocks.
  std::uint16_t refresh_us =
    64000; ///< SDRAM: every row refreshed within this, us.
  std::uint16_t rows      = 4096; ///< SDRAM: rows per bank.
  std::uint16_t columns   = 256;  ///< SDRAM: columns per row.
  std::uint16_t row_cycle = 70;   ///< SDRAM: tRC, ns.
  std::uint16_t ras       = 42;   ///< SDRAM: tRAS (active to precharge), ns.
  std::uint16_t self_refresh_exit = 70; ///< SDRAM: tXSR, ns.
  std::uint16_t write_recovery    = 15; ///< SDRAM: tWR, ns.
};

/// NAND flash geometry.
struct nand_config {
  std::uint16_t page_bytes  = 2048; ///< Bytes per page, without the spare area.
  std::uint16_t block_pages = 64;   ///< Pages per erase block.
  std::uint8_t  width       = 8;    ///< Data bits: 8 or 16.
};

/// A memory-mapped bank: `init(t)`, then plain memory at `base()` for `size`
/// bytes.
/// @tparam T the bank type.
template <typename T>
concept memory_bank = requires(T const &b, milliseconds t) {
  { b.init(t) } -> std::same_as<result<>>;
  { b.base() } -> std::same_as<std::byte *>;
  { T::size } -> std::convertible_to<std::size_t>;
};

/// A NAND flash: `init(t)`, `read_page`, `program_page`, `erase_block`.
/// @tparam T the flash type.
template <typename T>
concept nand_flash = requires(T const                   &n,
                              std::uint32_t              i,
                              std::span<std::byte>       rx,
                              std::span<std::byte const> tx,
                              milliseconds               t) {
  { n.init(t) } -> std::same_as<result<>>;
  { n.read_page(i, rx, t) } -> std::same_as<result<>>;
  { n.program_page(i, tx, t) } -> std::same_as<result<>>;
  { n.erase_block(i, t) } -> std::same_as<result<>>;
};

/// @}
} // namespace erworks::hal

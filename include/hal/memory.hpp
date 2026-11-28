#pragma once

// External memory interfaces. A memory-mapped bank (SRAM, NOR or PSRAM on
// FSMC/FMC, SDRAM after its init sequence, QSPI/OCTOSPI flash in mapped mode)
// is set up once and then read and written as plain memory at base():
//
//   template <auto G, unsigned Bank, hal::memory_config C>
//   struct sram_bank {                                // stm32hal: FSMC/FMC
//     static auto init(hal::milliseconds) -> hal::result<>;
//     static auto base() -> std::byte *;
//     static constexpr std::size_t size = ...;
//   };
//
// NAND is not mapped: pages are read and programmed through commands.
//
//   template <auto G, hal::nand_config C>
//   struct nand {
//     static auto init(hal::milliseconds) -> hal::result<>;
//     static auto read_page(std::uint32_t page, std::span<std::byte>,
//                           hal::milliseconds) -> hal::result<>;
//     static auto program_page(std::uint32_t page, std::span<std::byte const>,
//                              hal::milliseconds) -> hal::result<>;
//     static auto erase_block(std::uint32_t block, hal::milliseconds) -> hal::result<>;
//   };
//
// shortcut: guessed from FSMC/FMC and SDRAM datasheets, no implementation
// yet (no board here has the pins); revisit with the first driver.
#include <hal/error.hpp>
#include <hal/time.hpp>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>

namespace erworks::hal {

enum class MemoryKind : std::uint8_t { sram, psram, nor, sdram };

// Timings in nanoseconds, turned into bus clocks by the platform.
struct memory_config {
  MemoryKind    kind          = MemoryKind::sram;
  std::uint8_t  width         = 16; // data bits: 8, 16 or 32
  std::uint16_t address_setup = 0;  // ns
  std::uint16_t data_setup    = 0;  // ns (SDRAM: tRCD)
  std::uint16_t bus_turnaround = 0; // ns (SDRAM: tRP)
  // SDRAM only.
  std::uint8_t  cas_latency = 2;    // clocks
  std::uint16_t refresh_us  = 64'000; // all rows refreshed within
  std::uint16_t rows        = 4096;
};

struct nand_config {
  std::uint16_t page_bytes  = 2048;
  std::uint16_t block_pages = 64;
  std::uint8_t  width       = 8;
};

template <typename T>
concept memory_bank = requires(T const &b, milliseconds t) {
  { b.init(t) } -> std::same_as<result<>>;
  { b.base() } -> std::same_as<std::byte *>;
  { T::size } -> std::convertible_to<std::size_t>;
};

template <typename T>
concept nand_flash = requires(T const &n, std::uint32_t i, std::span<std::byte> rx,
                              std::span<std::byte const> tx, milliseconds t) {
  { n.init(t) } -> std::same_as<result<>>;
  { n.read_page(i, rx, t) } -> std::same_as<result<>>;
  { n.program_page(i, tx, t) } -> std::same_as<result<>>;
  { n.erase_block(i, t) } -> std::same_as<result<>>;
};

} // namespace erworks::hal

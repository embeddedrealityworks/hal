#pragma once

/// @defgroup multicore Multicore
/// Two cores on one chip: hardware semaphores guarding what they share, and
/// mailbox channels for telling the other core something is ready.
///
/// @code
/// // stm32hal: HSEM (H7, WB, WL)
/// struct hsem {
///   static constexpr unsigned count = 32;
///   static auto try_lock(unsigned i) -> bool; // one step, never waits
///   static void unlock(unsigned i);
/// };
///
/// // stm32hal: IPCC (WB, WL)
/// struct ipcc {
///   static constexpr unsigned channels = 6; // 1 to 6
///   // false: the last one not taken yet
///   static auto               send(unsigned ch) -> bool;
///   static auto pending(unsigned ch) -> bool; // the other core sent
///   // taken: its send() may go again
///   static void done(unsigned ch);
/// };
/// @endcode
///
/// The message itself is in shared RAM; the channel only says it is there.
#include <concepts>

namespace erworks::hal {
/// @addtogroup multicore
/// @{

/// Hardware semaphores: `count`, `try_lock(i)`, `unlock(i)`.
/// @tparam T the semaphore block type.
template <typename T>
concept hardware_semaphore = requires(T const &s, unsigned i) {
  { T::count } -> std::convertible_to<unsigned>;
  { s.try_lock(i) } -> std::same_as<bool>;
  { s.unlock(i) } -> std::same_as<void>;
};

/// Mailbox channels to the other core: `channels`, `send(ch)`,
/// `pending(ch)`, `done(ch)`.
/// @tparam T the mailbox type.
template <typename T>
concept mailbox = requires(T const &m, unsigned ch) {
  { T::channels } -> std::convertible_to<unsigned>;
  { m.send(ch) } -> std::same_as<bool>;
  { m.pending(ch) } -> std::same_as<bool>;
  { m.done(ch) } -> std::same_as<void>;
};

/// @}
} // namespace erworks::hal

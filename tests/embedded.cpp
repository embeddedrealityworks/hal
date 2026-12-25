// Every header and a log line, compiled for the target; never run. A target has
// no std::mutex, so the application gives the critical section.
#include <conc/concurrency.hpp>

#include <concepts>
#include <string_view>
#include <utility>

namespace {
struct test_policy {
  template <typename = void, std::invocable F, std::predicate... Pred>
  requires(sizeof...(Pred) < 2)
  static auto call_in_critical_section(F &&f, Pred &&...pred)
    -> decltype(std::forward<F>(f)()) {
    while (not(... and pred())) {}
    return std::forward<F>(f)();
  }
};

char line[128];
} // namespace

template <>
inline auto conc::injected_policy<> = test_policy{};

#include "headers_test.cpp"

template <>
inline auto logging::config<> = erworks::hal::log::config{&line[0]};

// Instantiates fmt with the target's libc++.
auto log_line(int number, std::string_view text) -> void {
  CIB_INFO("{:#010x} {:>5}", number, text);
}

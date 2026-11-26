// clock_base::delay and deadline on a mock clock that advances 1 ms per now() call.
#include <hal/time.hpp>

#include <boost/ut.hpp>

#include <cstdint>

namespace hal = erworks::hal;
using namespace hal::units;

namespace {
std::uint32_t mock_ms{};
int           now_calls{};

struct mock_clock : hal::clock_base {
  static auto now() -> hal::milliseconds {
    ++now_calls;
    return mock_ms++ * ms;
  }
};

static_assert(hal::monotonic_clock<mock_clock>);
static_assert(not hal::monotonic_clock<int>);
} // namespace

auto main() -> int {
  using namespace boost::ut;

  "delay waits the given time"_test = [] {
    mock_ms   = 100;
    now_calls = 0;
    mock_clock{}.delay(5 * ms);
    expect(mock_ms == 106U); // start at 100, returns on reading 105
    expect(now_calls == 6_i);
  };

  "delay across the wrap"_test = [] {
    mock_ms = UINT32_MAX - 1;
    mock_clock{}.delay(3 * ms);
    expect(mock_ms == 2U); // start at max-1, returns on reading 1
  };

  "zero delay returns at once"_test = [] {
    now_calls = 0;
    mock_clock{}.delay(0 * ms);
    expect(now_calls == 2_i);
  };

  "deadline turns true once the time has passed"_test = [] {
    mock_ms            = UINT32_MAX - 1; // across the wrap
    auto const expired = mock_clock{}.deadline(2 * ms); // start: max-1
    expect(not expired()); // max: 1 ms
    expect(expired());     // 0: 2 ms
  };
}

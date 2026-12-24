// hal::log::config: the lines it writes for cib's log macros.
#include <hal/log.hpp>

#include <boost/ut.hpp>

#include <cstdint>
#include <iterator>
#include <string>
#include <string_view>

using boost::ut::expect;
using boost::ut::operator""_test;

namespace {
std::string out;
enum class State : std::uint8_t { idle, busy = 7 };
} // namespace

template <>
inline auto logging::config<> =
  erworks::hal::log::config{std::back_inserter(out)};

auto main() -> int {
  "text without runtime arguments is copied"_test = [] {
    out.clear();
    CIB_ERROR("plain");
    expect(out == "ERROR [default]: plain\n");
  };

  "runtime arguments are formatted, enums as their value"_test = [] {
    out.clear();
    int         n    = -5;
    auto        reg  = 0xBEEFU;
    auto        s    = State::busy;
    char const *name = "i2c1";
    CIB_INFO("{} {:#010x} {} {:>5} {}", n, reg, s, std::string_view{"ab"},
             name);
    expect(out == "INFO [default]: -5 0x0000beef 7    ab i2c1\n");
  };
}

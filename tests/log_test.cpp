// hal::log::config formats cib log calls into its sinks.
#include <hal/log.hpp>

#include <boost/ut.hpp>

#include <iterator>
#include <string>

namespace {
std::string out;
enum class color : unsigned char { red = 2 };
} // namespace

template <>
inline auto logging::config<> =
  erworks::hal::log::config{std::back_inserter(out)};

auto main() -> int {
  using namespace boost::ut;

  "a log line"_test = [] {
    out.clear();
    CIB_INFO("tick {}", 42);
    expect(out == "INFO [default]: tick 42\n") << out;
  };

  "runtime values and enums"_test = [] {
    out.clear();
    auto       n = 7;          // runtime: formatted on the target
    auto       c = color::red; // runtime enum: its value
    CIB_WARN("n={} c={} k={}", n, c, color::red); // constant enum: its name
    expect(out == "WARN [default]: n=7 c=2 k=red\n") << out;
  };

  "lines append"_test = [] {
    out.clear();
    CIB_ERROR("a");
    CIB_TRACE("b");
    expect(out == "ERROR [default]: a\nTRACE [default]: b\n") << out;
  };
}

#include <paddlefish/util.h>

#include <iostream>
#include <string>

namespace {

int fail(const std::string &message)
{
  std::cerr << message << '\n';
  return 1;
}

} // namespace

int main()
{
  if (paddlefish::util::to_str(0) != "0")
    return fail("to_str(int) failed");
  if (paddlefish::util::to_str(1.0f) != "1")
    return fail("to_str(float) removed too much");
  if (paddlefish::util::to_str(1.25) != "1.25")
    return fail("to_str(double) formatted badly");
  if (paddlefish::util::to_str(1.250000L) != "1.25")
    return fail("to_str(long double) formatted badly");

  int values[] = {1, 2, 3};
  if (paddlefish::util::vector_to_string(values, 3) != "1 2 3")
    return fail("vector_to_string failed");
  if (paddlefish::util::vector_to_string(static_cast<int *>(nullptr), 0) != "")
    return fail("vector_to_string(empty) failed");

  double matrix[] = {1.0, 0.0, 0.0, 1.0, 10.5, -2.0};
  if (paddlefish::util::matrix23_contents_to_string(matrix) !=
      "1 0 0 1 10.5 -2")
    return fail("matrix23_contents_to_string failed");
  if (paddlefish::util::matrix23_to_string(nullptr) !=
      "/Matrix [ 1 0 0 1 0 0 ]")
    return fail("matrix23_to_string default failed");

  const std::string split = paddlefish::util::split_string("one two three four", 10);
  if (split.find('\n') == std::string::npos)
    return fail("split_string did not split");

  if (paddlefish::util::format_name("A B/#") != "A#20B#2F#23")
    return fail("format_name did not escape PDF name bytes");

  if (paddlefish::util::escape_string("a(b)c") != "a\\(b\\)c")
    return fail("escape_string did not escape parentheses");
  if (paddlefish::util::escape_string("plain") != "plain")
    return fail("escape_string changed a plain string");
  if (paddlefish::util::escape_string(std::string("a\\qb")) != "a\\\\qb")
    return fail("escape_string did not preserve an unknown escape");

  if (paddlefish::util::color_profile_ref(0) != "/DeviceRGB")
    return fail("color_profile_ref(DeviceRGB) failed");
  if (paddlefish::util::color_profile_ref(12) != "12 0 R")
    return fail("color_profile_ref(object) failed");

  return 0;
}

#include <paddlefish/flate.h>

#include <iostream>
#include <string>

int main()
{
#ifdef PADDLEFISH_USE_ZLIB
  auto fail = [](const std::string &message)
  {
    std::cerr << message << '\n';
    return 1;
  };

  const std::string original =
    "paddlefish flate test: compressible data compressible data compressible data";

  const std::string deflated = paddlefish::flate::deflate_string(original);
  if (deflated.empty())
    return fail("deflate_string returned empty output");
  if (deflated == original)
    return fail("deflate_string did not compress or transform input");

  const std::string inflated = paddlefish::flate::inflate_string(deflated, 10);
  if (inflated != original)
    return fail("inflate_string did not round-trip the original string");

  const char raw[] = {'a', '\0', 'b', 'c', '\0', 'd'};
  const std::string binary(raw, sizeof(raw));
  const std::string binary_deflated = paddlefish::flate::deflate_buffer(raw, sizeof(raw));
  const std::string binary_inflated = paddlefish::flate::inflate_string(binary_deflated, 10);
  if (binary_inflated != binary)
    return fail("binary deflate/inflate did not round-trip");

  if (paddlefish::flate::deflate_bound(0) == 0)
    return fail("deflate_bound(0) should be non-zero");

  return 0;
#else
  // When zlib is disabled the flate API is intentionally unavailable.
  return 0;
#endif
}

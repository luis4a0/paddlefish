#include <paddlefish/graphics_state.h>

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
  paddlefish::GraphicsState both(0.25, 0.5);
  both.set_object_number(7);
  const std::string contents = both.get_contents();
  if (contents.find("/Type /ExtGState") == std::string::npos)
    return fail("graphics state missing type");
  if (contents.find("/CA 0.25") == std::string::npos)
    return fail("graphics state missing stroking alpha");
  if (contents.find("/ca 0.5") == std::string::npos)
    return fail("graphics state missing non-stroking alpha");
  if (both.to_string() != "/s7 gs\n")
    return fail("graphics state command is wrong");

  const paddlefish::GraphicsState stroking((unsigned)GS_STROKING_ALPHA, 0.1);
  const std::string stroking_out = stroking.get_contents();
  if (stroking_out.find("/CA 0.1") == std::string::npos)
    return fail("stroking-only state missing CA");
  if (stroking_out.find("/ca ") != std::string::npos)
    return fail("stroking-only state should not set ca");

  const paddlefish::GraphicsState nonstroking((unsigned)GS_NONSTROKING_ALPHA, 0.9);
  const std::string nonstroking_out = nonstroking.get_contents();
  if (nonstroking_out.find("/ca 0.9") == std::string::npos)
    return fail("non-stroking-only state missing ca");
  if (nonstroking_out.find("/CA ") != std::string::npos)
    return fail("non-stroking-only state should not set CA");

  return 0;
}

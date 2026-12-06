#include <paddlefish/text.h>

#include <iostream>
#include <string>
#include <vector>

namespace {

int fail(const std::string &message)
{
  std::cerr << message << '\n';
  return 1;
}

} // namespace

int main()
{
  const paddlefish::Text simple(10.0, 20.0, "Hello");
  const std::string simple_out = simple.get_contents();
  if (simple_out.find("BT\n") == std::string::npos ||
      simple_out.find("10 20 Td\n") == std::string::npos ||
      simple_out.find("(Hello) Tj\n") == std::string::npos ||
      simple_out.find("ET\n") == std::string::npos)
    return fail("simple Text output is wrong");

  std::vector<std::string> lines;
  lines.push_back("one");
  lines.push_back("two");
  const paddlefish::Text multiline(1.0, 2.0, lines);
  const std::string multi_out = multiline.get_contents();
  if (multi_out.find("(one) Tj\nT*\n(two) Tj\n") == std::string::npos)
    return fail("multiline Text output is wrong");

  double matrix[6] = {2.0, 0.0, 0.0, 2.0, 5.0, 6.0};
  const paddlefish::Text matrix_text(matrix, "Hi");
  if (matrix_text.get_contents().find("2 0 0 2 5 6 Tm\n") == std::string::npos)
    return fail("matrix Text output is wrong");

  const paddlefish::Text mapped(0.0, 0.0, "AB", true);
  const std::string mapped_out = mapped.get_contents();
  const std::string expected("\000A\000B", 4);
  if (mapped_out.find("(" + expected + ") Tj\n") == std::string::npos)
    return fail("Text did not map bytes for CID fonts");

  return 0;
}

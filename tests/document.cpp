#include <paddlefish/document.h>
#include <paddlefish/page.h>

#include <iostream>
#include <sstream>
#include <string>

namespace {

int fail(const std::string &message)
{
  std::cerr << message << '\n';
  return 1;
}

bool contains(const std::string &haystack, const std::string &needle)
{
  return haystack.find(needle) != std::string::npos;
}

} // namespace

int main()
{
  paddlefish::Document document;

  const unsigned font = document.add_standard_type1_font("Helvetica");
  const unsigned font_again = document.add_standard_type1_font("Helvetica");
  // The API currently returns 0 when the same standard font is already present.
  // This is a behavior we lock in with a unit test (even if surprising).
  if (font == 0)
    return fail("first standard font id was zero");
  if (font_again != 0)
    return fail("duplicate standard font was not reported as existing id 0");

  const unsigned obj = document.add_custom_object("<< /Type /Example >>");
  if (obj == 0)
    return fail("custom object got invalid id");

  const unsigned stream_obj = document.add_custom_stream("hello", "/Foo /Bar", false);
  if (stream_obj == 0)
    return fail("custom stream got invalid id");

  auto page = paddlefish::PagePtr(new paddlefish::Page());
  page->add_text(font, 12, 72, 720, std::string("Hi"));
  document.push_back_page(page);

  std::ostringstream out;
  document.to_stream(out);
  const std::string pdf = out.str();

  if (!contains(pdf, "%PDF-1.4"))
    return fail("missing PDF header");
  if (!contains(pdf, "/Type /Catalog"))
    return fail("missing catalog");
  if (!contains(pdf, "/Type /Pages"))
    return fail("missing pages");
  if (!contains(pdf, "/Type /Page"))
    return fail("missing page");
  if (!contains(pdf, "/BaseFont /Helvetica"))
    return fail("missing Helvetica font");
  if (!contains(pdf, "/Type /Example"))
    return fail("missing custom object");
  if (!contains(pdf, "/Foo /Bar"))
    return fail("missing custom stream header");
  if (!contains(pdf, "xref"))
    return fail("missing xref");
  if (!contains(pdf, "trailer"))
    return fail("missing trailer");
  if (!contains(pdf, "startxref"))
    return fail("missing startxref");

  return 0;
}

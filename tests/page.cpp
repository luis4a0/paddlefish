#include <paddlefish/document.h>
#include <paddlefish/graphics_state.h>
#include <paddlefish/page.h>
#include <paddlefish/text.h>

#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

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
  auto page = paddlefish::PagePtr(new paddlefish::Page());
  page->set_label("Intro");
  page->set_mediabox(0, 0, 200, 100);

  const unsigned font_id = 7;
  page->add_text(font_id, 12.0, 10.0, 20.0, std::string("Hello"));

  std::vector<std::string> lines;
  lines.push_back("first");
  lines.push_back("second");
  page->add_text(10.0, 40.0, lines);

  double matrix[6] = {1, 0, 0, 1, 30, 50};
  page->add_text(matrix, std::string("Matrix"), false);

  page->set_colorspace(STROKING, COLORSPACE_DEVICERGB);
  page->set_color(NONSTROKING, 0.1, 0.2, 0.3);
  page->add_command("1 0 0 RG");

  auto gs = paddlefish::GraphicsStatePtr(new paddlefish::GraphicsState(0.4, 0.6));
  gs->set_object_number(33);
  page->set_graphics_state(gs);

  page->start_marked_content("Layer 1");
  page->add_command("0 0 10 10 re f");
  page->end_marked_content();

  page->add_custom_resource("/Dummy 99 0 R");

  std::vector<std::streamoff> offsets;
  std::ostringstream out;
  page->to_stream(out, std::back_inserter(offsets));

  const std::string pdf = out.str();

  if (page->get_label() != "Intro")
    return fail("page label was not preserved");
  if (offsets.empty())
    return fail("to_stream did not record offsets");
  if (!contains(pdf, "/MediaBox [ 0 0 200 100 ]"))
    return fail("mediabox missing");
  if (!contains(pdf, "/Font <<") || !contains(pdf, "/F7 7 0 R"))
    return fail("font resource missing");
  if (!contains(pdf, "(Hello) Tj"))
    return fail("text missing");
  if (!contains(pdf, "(first) Tj") || !contains(pdf, "(second) Tj"))
    return fail("multiline text missing");
  if (!contains(pdf, "/DeviceRGB CS"))
    return fail("colorspace command missing");
  if (!contains(pdf, "0.1 0.2 0.3 scn"))
    return fail("color command missing");
  if (!contains(pdf, "/s33 gs"))
    return fail("graphics state command missing");
  // Ocg::format_name keeps only alphanumerics, so "Layer 1" becomes "Layer1".
  if (!contains(pdf, "/OC /Layer1 BDC"))
    return fail("marked content start missing");
  if (!contains(pdf, "EMC"))
    return fail("marked content end missing");
  if (!contains(pdf, "/Properties <<"))
    return fail("OCG properties missing");
  if (!contains(pdf, "/Dummy 99 0 R"))
    return fail("custom resource missing");

  return 0;
}

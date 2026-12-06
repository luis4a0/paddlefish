#include <paddlefish/page.h>
#include <paddlefish/document.h>
#include <paddlefish/command.h>
#include <paddlefish/graphics_state.h>

#include <iostream>
#include <sstream>
#include <string>

namespace {

int fail(const std::string &message){ std::cerr<<message<<'\n'; return 1; }
bool contains(const std::string &h, const std::string &n){ return h.find(n)!=std::string::npos; }


}

int main()
{
  auto page = paddlefish::PagePtr(new paddlefish::Page());
  page->set_mediabox(0,0,300,200);
  page->add_command("0 0 m 10 10 l S");

  // multiple fonts/resources
  page->add_font(5);
  page->add_font(5); // duplicate should be ignored
  page->add_font(6);
  page->add_colorspace(COLORSPACE_DEVICERGB);
  page->add_pattern(77);
  page->add_shading(88);
  page->add_graphics_state(9);
  auto gs = paddlefish::GraphicsStatePtr(new paddlefish::GraphicsState(0.2, 0.3));
  gs->set_object_number(44);
  page->set_graphics_state(gs);

  // color/profile setters
  page->set_colorspace(STROKING, COLORSPACE_DEVICECMYK);
  page->set_colorspace(NONSTROKING, COLORSPACE_DEVICEGRAY);
  page->set_color(STROKING, 0.1, 0.2, 0.3, 0.4);
  page->set_color(NONSTROKING, 0.5);
  page->set_color(STROKING, 0.1, 0.2, 0.3);
  page->set_pattern(NONSTROKING, 77);
  page->draw_shading_pattern(88);

  // text states/modes
  const unsigned char pixels[] = {255,0,0, 0,255,0, 0,0,255, 255,255,255};
  const unsigned char mask[] = {0xF0};
  double m[6] = {10,0,0,10,1,2};
  unsigned decode[2] = {0,1};
  page->add_image_bytes(pixels, NULL, 8, 3, 2, 2, m, COLORSPACE_DEVICERGB, false);
  page->add_image_bytes(pixels, NULL, 8, 3, 2, 2, 5.0, 6.0, 20.0, 20.0, COLORSPACE_DEVICEGRAY, true);
  page->add_image_mask(mask, 4, 1, m, decode, false);


  paddlefish::Document doc;
  doc.push_back_page(page);
  // use a custom page resource string too
  page->add_custom_resource("/Dummy 1 0 R");

  std::ostringstream out;
  doc.to_stream(out);
  const std::string pdf = out.str();

  if (!contains(pdf, "0 0 m 10 10 l S")) return fail("command missing");
  if (!contains(pdf, "/F5 5 0 R")) return fail("font 5 missing");
  if (!contains(pdf, "/F6 6 0 R")) return fail("font 6 missing");
  if (!contains(pdf, "/Pt77 77 0 R")) return fail("pattern resource missing");
  if (!contains(pdf, "/s44 44 0 R")) return fail("gstate missing");
  if (!contains(pdf, "/sh88 88 0 R")) return fail("shading resource missing");
  if (!contains(pdf, "/DeviceCMYK CS")) return fail("stroking colorspace missing");
  if (!contains(pdf, "/DeviceGray cs")) return fail("nonstroking colorspace missing");
  if (!contains(pdf, "0.1 0.2 0.3 0.4 SCN")) return fail("cmyk stroke color missing");
  if (!contains(pdf, "0.5 scn")) return fail("gray nonstroke color missing");
  if (!contains(pdf, "/Pattern cs") || !contains(pdf, "/Pt77 scn")) return fail("pattern color missing");
  if (!contains(pdf, "/sh88 sh")) return fail("shading draw missing");
  if (!contains(pdf, "/Subtype /Image")) return fail("image missing");
  if (!contains(pdf, "/ImageMask true")) return fail("mask missing");
  if (!contains(pdf, "/Dummy 1 0 R")) return fail("custom resource missing");

  return 0;
}

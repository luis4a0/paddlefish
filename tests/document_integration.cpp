#include <paddlefish/document.h>
#include <paddlefish/page.h>

#ifdef PADDLEFISH_USE_STB_TRUETYPE
#include <paddlefish/truetype.h>
#endif

#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <filesystem>
#include <random>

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

std::string make_temp_path(const std::string &suffix)
{
  static unsigned counter = 0;
  const std::filesystem::path candidate =
      std::filesystem::temp_directory_path() /
      ("paddlefish-docint-" + std::to_string(std::random_device{}()) + "-" +
       std::to_string(counter++) + suffix);
  return candidate.string();
}

struct TempFile {
  std::string path;
  explicit TempFile(const std::string &p): path(p) {}
  ~TempFile() { if (!path.empty()) std::remove(path.c_str()); }
};

bool write_file(const std::string &path, const std::string &contents)
{
  std::ofstream out(path.c_str(), std::ios::binary);
  if (!out.good())
    return false;
  out.write(contents.data(), static_cast<std::streamsize>(contents.size()));
  return out.good();
}

} // namespace

int main()
{
  paddlefish::Document document;
  document.add_comment("integration test comment");

  // ICC profile from buffer.
  const char icc_buf[] = "fake-icc-profile-data";
  const unsigned icc_buf_id = document.add_icc_color_profile(
      icc_buf, static_cast<unsigned>(sizeof(icc_buf) - 1), 3, false);
  if (icc_buf_id == 0)
    return fail("icc profile from buffer returned 0");

  // ICC profile from file.
  const std::string icc_path = make_temp_path(".icc");
  if (icc_path.empty())
    return fail("failed to create temp path");
  TempFile icc_file(icc_path);
  if (!write_file(icc_path, "icc-file-contents"))
    return fail("failed to write temp icc file");
  const unsigned icc_file_id = document.add_icc_color_profile(icc_path, 3, true);
  if (icc_file_id == 0 || icc_file_id == icc_buf_id)
    return fail("icc profile from file returned bad id");

  double white[3] = {0.9505, 1.0, 1.089};
  double black[3] = {0.0, 0.0, 0.0};
  double gamma[3] = {2.2, 2.2, 2.2};
  double matrix[9] = {1,0,0, 0,1,0, 0,0,1};
  const unsigned calrgb = document.add_calrgb_color_profile(white, black, gamma, matrix);
  const unsigned calgray = document.add_calgray_color_profile(white, NULL, NULL);
  unsigned char red[3] = {255,0,0};
  unsigned char green[3] = {0,255,0};
  unsigned char *colors[2] = {red, green};
  const unsigned indexed = document.add_indexed_color_profile(
      COLORSPACE_DEVICERGB, colors, 2, 3);
  const unsigned sep = document.add_separation_color_space(
      "PANTONE 123 C", COLORSPACE_DEVICECMYK, calgray);
  if (!calrgb || !calgray || !indexed || !sep)
    return fail("color profile ids were zero");

  // Custom streams.
  const unsigned raw_stream = document.add_custom_stream("stream-data", "/MyKey /MyVal", false);
  const unsigned flate_stream = document.add_custom_stream("flate-data", "", true);
  const std::string stream_path = make_temp_path(".bin");
  if (stream_path.empty())
    return fail("failed to create temp stream path");
  TempFile stream_file(stream_path);
  if (!write_file(stream_path, "file-stream-data"))
    return fail("failed to write temp stream file");
  const unsigned file_stream = document.add_custom_stream_from_file(stream_path, "/FromFile true", false);
  if (!raw_stream || !flate_stream || !file_stream)
    return fail("custom stream ids were zero");

  // Image resource + page reference.
  const unsigned char pixels[] = {255,0,0, 0,255,0, 0,0,255, 255,255,255};
  const unsigned char soft[] = {255, 128, 64, 0};
  const unsigned image_id = document.add_image_resource(pixels, soft, 8, 3, 2, 2, 10, 10,
      COLORSPACE_DEVICERGB, true);
  if (image_id == 0)
    return fail("image resource id was zero");
  // same image bytes can be added again as a separate resource (no dedupe API)
  const unsigned image_id2 = document.add_image_resource(pixels, NULL, 8, 3, 2, 2, 10, 10,
      COLORSPACE_DEVICERGB, false);
  if (image_id2 == 0 || image_id2 == image_id)
    return fail("second image resource id unexpected");

  auto page = paddlefish::PagePtr(new paddlefish::Page());
  page->add_image_resource(image_id);
  double m[6] = {10,0,0,10,10,10};
  page->add_image_bytes(pixels, NULL, 8, 3, 2, 2, m, COLORSPACE_DEVICERGB, false);
  document.push_back_page(page);

#ifdef PADDLEFISH_USE_STB_TRUETYPE
  const std::string font_path = PADDLEFISH_TEST_FONT;
  paddlefish::TrueTypeFontPtr font;
  try {
    font = paddlefish::TrueTypeFontPtr(new paddlefish::TrueTypeFont(font_path));
  } catch (const std::exception &e) {
    return fail(std::string("failed to load test font: ") + e.what());
  }

  const unsigned tt1 = document.add_truetype_font(font, true);
  const unsigned tt2 = document.add_truetype_font(font, false);
  if (!tt1 || !tt2 || tt1 == tt2)
    return fail("truetype font ids are wrong");

  const std::pair<unsigned, std::string> cid = document.add_type2_cid_font(font, true, "");
  if (cid.first == 0 || cid.second.empty())
    return fail("type2 cid font failed");
  const unsigned t0 = document.add_type0_font(cid);
  if (t0 == 0)
    return fail("type0 font failed");
#endif

  std::ostringstream out;
  try
  {
    document.to_stream(out);
  }
  catch (const std::exception &e)
  {
    return fail(std::string("to_stream threw: ") + e.what());
  }
  const std::string pdf = out.str();

  if (!contains(pdf, "% integration test comment"))
    return fail("comment missing");
  if (!contains(pdf, "/MyKey /MyVal"))
    return fail("raw custom stream header missing");
  if (!contains(pdf, "stream-data"))
    return fail("raw custom stream data missing");
  if (!contains(pdf, "/FromFile true"))
    return fail("file stream extra header missing");
  if (!contains(pdf, "file-stream-data"))
    return fail("file stream data missing");
  if (!contains(pdf, "/ICCBased"))
    return fail("ICC profile missing");
  if (!contains(pdf, "fake-icc-profile-data"))
    return fail("ICC buffer data missing");
  if (!contains(pdf, "/CalRGB"))
    return fail("CalRGB missing");
  if (!contains(pdf, "/CalGray"))
    return fail("CalGray missing");
  if (!contains(pdf, "/Indexed"))
    return fail("Indexed missing");
  if (!contains(pdf, "/Separation /PANTONE#20123#20C"))
    return fail("Separation missing");
  if (!contains(pdf, "/Subtype /Image"))
    return fail("image resource missing");
  if (!contains(pdf, "/SMask"))
    return fail("soft mask missing");
  // page-embedded image should produce an XObject resource
  if (!contains(pdf, "/Subtype /Image"))
    return fail("image object missing");


#ifdef PADDLEFISH_USE_STB_TRUETYPE
  if (!contains(pdf, "/Type /FontDescriptor"))
    return fail("font descriptor missing");
  if (!contains(pdf, "/W "))
    return fail("widths missing");
  if (!contains(pdf, "/CIDToGIDMap"))
    return fail("CIDToGIDMap missing");
  if (!contains(pdf, "/Length1 "))
    return fail("embedded font length1 missing");
  if (!contains(pdf, "/Type /Font\n   /Subtype /Type0"))
    return fail("Type0 font missing");
#endif

  return 0;
}

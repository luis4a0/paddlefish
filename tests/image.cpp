#include <paddlefish/document.h>
#include <paddlefish/image.h>
#include <paddlefish/page.h>

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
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
  const unsigned char pixels[] = {
    255, 0, 0,
    0, 255, 0
  };
  double matrix[6] = {10.0, 0.0, 0.0, 20.0, 1.0, 2.0};
  paddlefish::Image raw(pixels, false, 8, 3, 2, 1, matrix,
                        COLORSPACE_DEVICERGB, false);

  if (raw.get_image_type() != paddlefish::Image::Type::RAW)
    return fail("raw image type wrong");
  if (raw.get_bits_per_component() != 8)
    return fail("raw image bpc wrong");
  if (raw.get_number_of_channels() != 3)
    return fail("raw image channels wrong");
  if (raw.get_image_width() != 2 || raw.get_image_height() != 1)
    return fail("raw image size wrong");
  if (raw.has_soft_mask())
    return fail("raw image unexpectedly has soft mask");

  const std::string contents = raw.get_contents();
  if (!contains(contents, "10 0 0 20 1 2 cm"))
    return fail("image matrix missing");
  if (!contains(contents, "Do\nQ\n"))
    return fail("image draw command missing");

  std::ostringstream out;
  const unsigned written = raw.write_image(out, 50);
  const std::string obj = out.str();
  if (written == 0)
    return fail("write_image wrote no bytes");
  if (!contains(obj, "50 0 obj"))
    return fail("image object number missing");
  if (!contains(obj, "/Subtype /Image"))
    return fail("image subtype missing");
  if (!contains(obj, "/Width 2"))
    return fail("image width missing");
  if (!contains(obj, "/Height 1"))
    return fail("image height missing");
  if (!contains(obj, "/ColorSpace /DeviceRGB"))
    return fail("image colorspace missing");

  const unsigned char mask[] = {0xF0};
  unsigned decode[2] = {0, 1};
  paddlefish::Image mask_image(mask, 4, 1, matrix, decode, false);
  if (mask_image.get_image_type() != paddlefish::Image::Type::IMAGE_MASK)
    return fail("mask image type wrong");
  std::ostringstream mask_out;
  mask_image.write_image(mask_out, 60);
  const std::string mask_obj = mask_out.str();
  if (!contains(mask_obj, "/ImageMask true"))
    return fail("image mask flag missing");
  if (!contains(mask_obj, "/Decode [ 0 1 ]"))
    return fail("image mask decode missing");

#ifdef PADDLEFISH_USE_STB_IMAGE
  {
    const std::string rgb = std::string(PADDLEFISH_TEST_RESOURCES_DIR) + "/orgonite.jpg";
    const std::string gray = std::string(PADDLEFISH_TEST_RESOURCES_DIR) + "/orgonite_gray.jpg";
    const std::string cmyk = std::string(PADDLEFISH_TEST_RESOURCES_DIR) + "/orgonite_cmyk.jpg";

    paddlefish::DocumentPtr doc(new paddlefish::Document());
    paddlefish::PagePtr p(new paddlefish::Page());

    // Existing explicit-size JPEG API should still work.
    p->add_jpeg_image(rgb, 1280, 1280, 10, 10, 100, 100, COLORSPACE_DEVICERGB);

    // New JPEG APIs (when PADDLEFISH_USE_STB_IMAGE is enabled): infer
    // intrinsic size and (for AUTO) colorspace.
    p->add_jpeg_image(rgb, 120, 10, 100, 100, COLORSPACE_AUTO);
    double matrix23[6] = {100.0, 0.0, 0.0, 100.0, 230.0, 10.0};
    p->add_jpeg_image(gray, matrix23, COLORSPACE_AUTO);

    doc->push_back_page(p);
    std::ostringstream pdf;
    doc->to_stream(pdf);
    const std::string outpdf = pdf.str();
    if (!contains(outpdf, "/Subtype /Image"))
      return fail("JPEG auto test missing image object");
    if (!contains(outpdf, "/DCTDecode"))
      return fail("JPEG auto test missing DCTDecode filter");
    if (!contains(outpdf, "/ColorSpace /DeviceRGB"))
      return fail("JPEG auto test missing inferred RGB colorspace");
    if (!contains(outpdf, "/ColorSpace /DeviceGray"))
      return fail("JPEG auto test missing inferred gray colorspace");

    // Explicit colorspace override must still be honored.
    paddlefish::DocumentPtr doc2(new paddlefish::Document());
    paddlefish::PagePtr p2(new paddlefish::Page());
    p2->add_jpeg_image(rgb, 10, 10, 100, 100, COLORSPACE_DEVICEGRAY);
    doc2->push_back_page(p2);
    std::ostringstream pdf2;
    doc2->to_stream(pdf2);
    if (!contains(pdf2.str(), "/ColorSpace /DeviceGray"))
      return fail("JPEG auto explicit colorspace override missing");

    // COLORSPACE_AUTO also works with explicit-size JPEG overloads.
    paddlefish::DocumentPtr doc3(new paddlefish::Document());
    paddlefish::PagePtr p3(new paddlefish::Page());
    p3->add_jpeg_image(gray, 1280, 1280, 10, 10, 100, 100, COLORSPACE_AUTO);
    doc3->push_back_page(p3);
    std::ostringstream pdf3;
    doc3->to_stream(pdf3);
    if (!contains(pdf3.str(), "/ColorSpace /DeviceGray"))
      return fail("explicit-size JPEG overload did not infer AUTO colorspace");

    // Explicit-size JPEG overload with matrix and AUTO colorspace.
    paddlefish::DocumentPtr doc3b(new paddlefish::Document());
    paddlefish::PagePtr p3b(new paddlefish::Page());
    double matrixRgb[6] = {100.0, 0.0, 0.0, 100.0, 10.0, 10.0};
    p3b->add_jpeg_image(rgb, 1280, 1280, matrixRgb, COLORSPACE_AUTO);
    doc3b->push_back_page(p3b);
    std::ostringstream pdf3b;
    doc3b->to_stream(pdf3b);
    if (!contains(pdf3b.str(), "/ColorSpace /DeviceRGB"))
      return fail("explicit-size JPEG matrix overload did not infer AUTO colorspace");

    // Explicit-size overload with explicit colorspace keeps override.
    paddlefish::DocumentPtr doc3c(new paddlefish::Document());
    paddlefish::PagePtr p3c(new paddlefish::Page());
    p3c->add_jpeg_image(rgb, 1280, 1280, 10, 10, 100, 100, COLORSPACE_DEVICEGRAY);
    doc3c->push_back_page(p3c);
    std::ostringstream pdf3c;
    doc3c->to_stream(pdf3c);
    if (!contains(pdf3c.str(), "/ColorSpace /DeviceGray"))
      return fail("explicit-size JPEG overload explicit colorspace override missing");

    // CMYK JPEG: manual colorspace selection must work.
    paddlefish::DocumentPtr doc4(new paddlefish::Document());
    paddlefish::PagePtr p4(new paddlefish::Page());
    p4->add_jpeg_image(cmyk, 1280, 1280, 10, 10, 100, 100, COLORSPACE_DEVICECMYK);
    doc4->push_back_page(p4);
    std::ostringstream pdf4;
    doc4->to_stream(pdf4);
    if (!contains(pdf4.str(), "/ColorSpace /DeviceCMYK"))
      return fail("manual CMYK JPEG colorspace missing");

    // CMYK JPEG with AUTO: accepted and embedded as JPEG (colorspace inferred from JPEG metadata).
    paddlefish::DocumentPtr doc4b(new paddlefish::Document());
    paddlefish::PagePtr p4b(new paddlefish::Page());
    p4b->add_jpeg_image(cmyk, 10, 10, 100, 100, COLORSPACE_AUTO);
    doc4b->push_back_page(p4b);
    std::ostringstream pdf4b;
    doc4b->to_stream(pdf4b);
    const std::string outpdf4b = pdf4b.str();
    if (!contains(outpdf4b, "/Subtype /Image"))
      return fail("CMYK AUTO JPEG test missing image object");
    if (!contains(outpdf4b, "/DCTDecode"))
      return fail("CMYK AUTO JPEG test missing DCTDecode filter");
    if (!contains(outpdf4b, "/ColorSpace /DeviceCMYK"))
      return fail("CMYK AUTO JPEG test missing inferred DeviceCMYK colorspace");
    if (!contains(outpdf4b, "/Decode [ 1 0 1 0 1 0 1 0 ]"))
      return fail("CMYK AUTO JPEG test missing Adobe CMYK decode array");

    // Non-JPEG input must be rejected by JPEG helpers.
    const std::string not_jpeg = std::string(PADDLEFISH_TEST_RESOURCES_DIR) + "/sRGB.icc";
    bool rejected = false;
    try
    {
      paddlefish::Page p3;
      p3.add_jpeg_image(not_jpeg, 10, 10, 100, 100, COLORSPACE_AUTO);
    }
    catch (const std::runtime_error &)
    {
      rejected = true;
    }
    if (!rejected)
      return fail("non-JPEG file should be rejected by add_jpeg_image");

    rejected = false;
    try
    {
      paddlefish::Page p3d;
      p3d.add_jpeg_image(not_jpeg, 1280, 1280, 10, 10, 100, 100, COLORSPACE_AUTO);
    }
    catch (const std::runtime_error &)
    {
      rejected = true;
    }
    if (!rejected)
      return fail("non-JPEG file should be rejected by explicit-size add_jpeg_image");

    rejected = false;
    try
    {
      paddlefish::Page p4;
      p4.add_jpeg_image(std::string(PADDLEFISH_TEST_RESOURCES_DIR) + "/no-such-file.jpg",
                        10, 10, 100, 100, COLORSPACE_AUTO);
    }
    catch (const std::runtime_error &)
    {
      rejected = true;
    }
    if (!rejected)
      return fail("missing JPEG file should be rejected by add_jpeg_image");
  }
#else
  (void)fail;
#endif

  return 0;
}

#include <paddlefish/image.h>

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

  return 0;
}

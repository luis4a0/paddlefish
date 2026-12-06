#include <paddlefish/color_profile.h>
#include <paddlefish/colorspace_properties.h>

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
  double white[3] = {0.9505, 1.0, 1.089};
  double black[3] = {0.0, 0.0, 0.0};
  double gamma[3] = {2.2, 2.2, 2.2};
  double matrix[9] = {
    1, 0, 0,
    0, 1, 0,
    0, 0, 1
  };

  const paddlefish::ColorProfile calrgb(paddlefish::ColorProfile::Type::CALRGB,
                                        white, black, gamma, matrix);
  const std::string calrgb_out = calrgb.get_contents();
  if (calrgb_out.find("/CalRGB") == std::string::npos)
    return fail("CalRGB missing type");
  if (calrgb_out.find("/WhitePoint") == std::string::npos)
    return fail("CalRGB missing white point");
  if (calrgb_out.find("/Matrix") == std::string::npos)
    return fail("CalRGB missing matrix");

  const paddlefish::ColorProfile calgray(paddlefish::ColorProfile::Type::CALGRAY,
                                         white, nullptr, nullptr, nullptr);
  const std::string calgray_out = calgray.get_contents();
  if (calgray_out.find("/CalGray") == std::string::npos)
    return fail("CalGray missing type");
  if (calgray_out.find("/BlackPoint") != std::string::npos)
    return fail("CalGray should omit black point when null");

  unsigned char red[3] = {255, 0, 0};
  unsigned char green[3] = {0, 255, 0};
  unsigned char *colors[2] = {red, green};
  const paddlefish::ColorProfile indexed(paddlefish::ColorProfile::Type::INDEXED,
                                         COLORSPACE_DEVICERGB, colors, 2, 3);
  const std::string indexed_out = indexed.get_contents();
  if (indexed_out.find("/Indexed") == std::string::npos ||
      indexed_out.find("/DeviceRGB") == std::string::npos ||
      indexed_out.find("  1\n") == std::string::npos)
    return fail("Indexed color profile output is wrong");

  const paddlefish::ColorProfile icc(paddlefish::ColorProfile::Type::ICC, 42);
  if (icc.get_contents() != "[ /ICCBased 42 0 R ]")
    return fail("ICC color profile output is wrong");

  const paddlefish::ColorProfile sep(paddlefish::ColorProfile::Type::SEPARATION,
                                     "PANTONE 123 C", COLORSPACE_DEVICECMYK, 99);
  const std::string sep_out = sep.get_contents();
  if (sep_out.find("/Separation /PANTONE#20123#20C /DeviceCMYK 99 0 R") == std::string::npos)
    return fail("Separation color profile output is wrong");

  bool threw = false;
  try
  {
    (void)paddlefish::ColorProfile(paddlefish::ColorProfile::Type::ICC,
                                   white, black, gamma, matrix);
  }
  catch (const std::exception &)
  {
    threw = true;
  }
  if (!threw)
    return fail("ICC constructor accepted CalRGB arguments");

  return 0;
}

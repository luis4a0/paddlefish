// Copyright (c) 2026 Luis Peñaranda. All rights reserved.
//
// This file is part of paddlefish.
//
// Paddlefish is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// Paddlefish is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with paddlefish.  If not, see <http://www.gnu.org/licenses/>.

#include <paddlefish/font.h>
#include <paddlefish/truetype.h>

#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

static_assert(!std::is_copy_constructible<paddlefish::TrueTypeFont>::value,
              "TrueTypeFont must not be copy-constructible");
static_assert(!std::is_copy_assignable<paddlefish::TrueTypeFont>::value,
              "TrueTypeFont must not be copy-assignable");
static_assert(!std::is_move_constructible<paddlefish::TrueTypeFont>::value,
              "TrueTypeFont must not be move-constructible");
static_assert(!std::is_move_assignable<paddlefish::TrueTypeFont>::value,
              "TrueTypeFont must not be move-assignable");

namespace {

int fail(const std::string &message)
{
  std::cerr << message << '\n';
  return 1;
}

bool throws_runtime_error(const std::filesystem::path &font_path)
{
  try
  {
    paddlefish::TrueTypeFont font(font_path);
  }
  catch (const std::runtime_error &)
  {
    return true;
  }

  return false;
}

bool write_bytes(const std::filesystem::path &path,
                 const std::vector<unsigned char> &bytes)
{
  std::ofstream output(path, std::ios::binary | std::ios::trunc);
  if (!output)
    return false;

  if (!bytes.empty())
    output.write(reinterpret_cast<const char*>(bytes.data()), bytes.size());

  return static_cast<bool>(output);
}

} // namespace

int main()
{
  const std::filesystem::path font_path(PADDLEFISH_TEST_FONT);

  std::error_code error;
  const auto file_size = std::filesystem::file_size(font_path, error);
  if (error || file_size == 0 ||
      file_size > std::numeric_limits<std::size_t>::max())
    return fail("Unable to stat the test font");

  const std::size_t size = static_cast<std::size_t>(file_size);

  std::ifstream input(font_path, std::ios::binary);
  if (!input)
    return fail("Unable to open the test font");

  std::vector<char> expected(size);
  input.read(expected.data(), static_cast<std::streamsize>(size));
  if (!input)
    return fail("Unable to read the test font");

  paddlefish::TrueTypeFontPtr ttf(new paddlefish::TrueTypeFont(font_path));

  if (!ttf->get_font_data())
    return fail("The TrueType font buffer is empty");

  if (ttf->get_font_size() != size)
    return fail("The TrueType font buffer has the wrong size");

  if (std::memcmp(ttf->get_font_data(), expected.data(), size) != 0)
    return fail("The TrueType font buffer does not match the font file");

  paddlefish::Font font(paddlefish::Font::Type::TRUE_TYPE, ttf,
                        EMBEDDED_FONT);
  const std::string program = font.get_font_program();

  if (program.size() != size)
    return fail("The font program has the wrong size");

  if (std::memcmp(program.data(), expected.data(), size) != 0)
    return fail("The font program does not match the font file");

  if (font.get_file_name() != font_path.generic_string())
    return fail("The TrueType font reported the wrong file name");

  paddlefish::Font not_embedded(paddlefish::Font::Type::TRUE_TYPE, ttf,
                                NOT_EMBEDDED);
  if (!not_embedded.get_font_program().empty())
    return fail("A non-embedded font must not return a font program");

  const std::string name = ttf->get_font_name();
  paddlefish::TrueTypeFont from_temporary{std::filesystem::path(font_path)};
  if (from_temporary.get_font_name() != name)
    return fail("A font path temporary was not handled correctly");

  paddlefish::Font standard("Helvetica");
  if (!standard.get_file_name().empty() || !standard.get_font_program().empty())
    return fail("A standard font must not report a TrueType file or program");

  paddlefish::Font cid(paddlefish::Font::Type::CID_TYPE_2, ttf, NOT_EMBEDDED);
  if (cid.get_contents().find("/CIDToGIDMap /Identity") == std::string::npos)
    return fail("The CID font map reference was not initialized");

  if (!throws_runtime_error(font_path.parent_path() / "missing-font.ttf"))
    return fail("A missing font file did not throw");

  bool index_threw = false;
  try
  {
    paddlefish::TrueTypeFont invalid_index(font_path, 1);
  }
  catch (const std::runtime_error &)
  {
    index_threw = true;
  }
  if (!index_threw)
    return fail("An out-of-range font index did not throw");

  auto rejects_invalid_font =
    [&error](const char *file_name,
             const std::vector<unsigned char> &bytes) -> bool
    {
      const std::filesystem::path path =
        std::filesystem::temp_directory_path() / file_name;
      const bool written = write_bytes(path, bytes);
      const bool threw = written && throws_runtime_error(path);
      std::filesystem::remove(path, error);
      return written && threw;
    };

  if (!rejects_invalid_font("paddlefish-empty-font.ttf", {}))
    return fail("An empty font file did not throw");

  if (!rejects_invalid_font(
        "paddlefish-short-font.ttf",
        {'n', 'o', 't', ' ', 'a', ' ', 'f', 'o', 'n', 't'}))
    return fail("A short font file did not throw");

  if (!rejects_invalid_font(
        "paddlefish-huge-table-count.ttf",
        {0x00, 0x01, 0x00, 0x00, 0xff, 0xff,
         0x00, 0x00, 0x00, 0x00, 0x00, 0x00}))
    return fail("A font with a huge table count did not throw");

  if (!rejects_invalid_font(
        "paddlefish-truncated-ttc.ttf",
        {'t', 't', 'c', 'f', 0x00, 0x01, 0x00, 0x00,
         0x00, 0x00, 0x00, 0x01}))
    return fail("A truncated font collection did not throw");

  if (!rejects_invalid_font(
        "paddlefish-invalid-table.ttf",
        {0x00, 0x01, 0x00, 0x00, 0x00, 0x01,
         0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
         'h', 'e', 'a', 'd', 0x00, 0x00, 0x00, 0x00,
         0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x36}))
    return fail("A font with an invalid table range did not throw");

  return 0;
}

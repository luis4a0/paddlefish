// Copyright (c) 2026 Luis Peñaranda. All rights reserved.
//
// This file is part of paddlefish.
//
// Paddlefish is free software: you can redistribute it and/or modify
// it under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation, either version 2.1 of the License, or
// (at your option) any later version.
//
// Paddlefish is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Lesser General Public License for more details.
//
// You should have received a copy of the GNU Lesser General Public License
// along with paddlefish.  If not, see <http://www.gnu.org/licenses/>.

#include <paddlefish/document.h>
#include <paddlefish/font.h>
#include <paddlefish/cid_to_gid.h>
#include <paddlefish/truetype.h>
#include <paddlefish/util.h>

#include <cstring>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#ifdef PADDLEFISH_USE_ZLIB
#include <zlib.h>
#endif

#include <paddlefish/document.h>
#include <paddlefish/page.h>
#include <paddlefish/text.h>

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

bool throws_with_message(const std::filesystem::path &font_path,
                         const std::string &expected)
{
  try
  {
    paddlefish::TrueTypeFont font(font_path);
  }
  catch (const std::runtime_error &error)
  {
    return std::string(error.what()).find(expected) != std::string::npos;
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

// Big-endian readers for the sfnt table directory. The callers make sure
// that the four bytes starting at the given offset are inside the buffer.
uint16_t read_u16(const std::string &data, size_t offset)
{
  return static_cast<uint16_t>(
    (static_cast<uint16_t>(static_cast<unsigned char>(data[offset])) << 8) |
    static_cast<unsigned char>(data[offset + 1]));
}

uint32_t read_u32(const std::string &data, size_t offset)
{
  return (static_cast<uint32_t>(static_cast<unsigned char>(data[offset])) << 24) |
         (static_cast<uint32_t>(static_cast<unsigned char>(data[offset + 1])) << 16) |
         (static_cast<uint32_t>(static_cast<unsigned char>(data[offset + 2])) << 8) |
         static_cast<uint32_t>(static_cast<unsigned char>(data[offset + 3]));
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

  if (ttf->get_first_char() != 0 || ttf->get_last_char() != 255)
    return fail("The TrueType font reported the wrong character range");

  const uint16_t glyph_a = ttf->get_glyph_index('A');
  if (glyph_a == 0)
    return fail("The letter A has no glyph");

  if (ttf->get_glyph_index(0xffff) != 0)
    return fail("An unmapped code point reported a glyph");

  long ignored_widths[2] = {-1, -1};
  ttf->get_widths('B', 'A', ignored_widths);
  if (ignored_widths[0] != -1 || ignored_widths[1] != -1)
    return fail("An inverted width range was not ignored");

  long widths[256] = {};
  ttf->get_widths(0, 255, widths);
  if (widths['A'] <= 0)
    return fail("The letter A has no advance width");

  if (!(ttf->get_scale() > 0))
    return fail("The TrueType font reported an invalid scale");

  double bbox[4] = {};
  ttf->get_bbox(bbox);
  if (!(bbox[2] > bbox[0] && bbox[3] > bbox[1]))
    return fail("The TrueType font reported an invalid bounding box");

  double ascent = 0;
  double descent = 0;
  double line_gap = 0;
  ttf->get_vmetrics(&ascent, &descent, &line_gap);
  if (!(ascent > 0) || descent > 0)
    return fail("The TrueType font reported invalid vertical metrics");

  if (ttf->get_cap_height() <= 0)
    return fail("The TrueType font reported an invalid cap height");

  if (ttf->get_cap_height() != 1462)
    return fail("The font did not report the OS/2 cap height");

  if (ttf->get_flags() != 32)
    return fail("An upright Unicode font was not marked nonsymbolic");

  if (ttf->get_italic_angle() != 0.0)
    return fail("An upright font reported an italic angle");

  if (ttf->get_stemv() != 109)
    return fail("The font did not report the expected StemV");

  paddlefish::Font font(paddlefish::Font::Type::TRUE_TYPE, ttf,
                        EMBEDDED_FONT);
  const std::string program = font.get_font_program();

  if (program.size() != size)
    return fail("The font program has the wrong size");

  if (std::memcmp(program.data(), expected.data(), size) != 0)
    return fail("The font program does not match the font file");

  if (font.get_file_name() != font_path.generic_string())
    return fail("The TrueType font reported the wrong file name");

  {
    paddlefish::Font copy(font);
    if (copy.get_font_program() != program)
      return fail("A copied font did not preserve the font program");
  }

  {
    const paddlefish::Font &const_font = font;
    if (const_font.get_widths().empty())
      return fail("A constant font reported no widths");

    paddlefish::Font first_subset(paddlefish::Font::Type::TRUE_TYPE, ttf,
                                  SUBSET);
    paddlefish::Font second_subset(paddlefish::Font::Type::TRUE_TYPE, ttf,
                                   SUBSET);
    if (first_subset.get_name() == second_subset.get_name())
      return fail("Two fonts received the same subset tag");
  }

  // The embedded program must be the snapshot that was validated when the
  // font was loaded, not a later read of the source file. FontFile2 must also
  // declare the uncompressed program length.
  const std::filesystem::path snapshot_path =
    std::filesystem::temp_directory_path() / "paddlefish-snapshot-font.ttf";
  std::filesystem::copy_file(font_path, snapshot_path,
                             std::filesystem::copy_options::overwrite_existing,
                             error);
  if (error)
    return fail("Unable to copy the test font");

  paddlefish::TrueTypeFontPtr snapshot(
    new paddlefish::TrueTypeFont(snapshot_path));
  std::filesystem::remove(snapshot_path, error);
  if (error || std::filesystem::exists(snapshot_path))
    return fail("Unable to remove the snapshot font");

  try
  {
    paddlefish::Document document;
    document.add_truetype_font(snapshot, true);
    document.add_type2_cid_font(snapshot, true);

    std::ostringstream pdf;
    document.to_stream(pdf);
    const std::string contents = pdf.str();

    if (contents.find("/Subtype /TrueType") == std::string::npos)
      return fail("The document did not contain the embedded TrueType font");
    if (contents.find("/Subtype /CIDFontType2") == std::string::npos)
      return fail("The document did not contain the embedded CID font");
    if (contents.find("/Length1 " + std::to_string(size)) == std::string::npos)
      return fail("The embedded font stream did not declare /Length1");
  }
  catch (const std::exception &exception)
  {
    return fail(std::string("Unable to embed the font snapshot: ") +
                exception.what());
  }

  if (paddlefish::util::format_name("A/B#C\nD") != "A#2FB#23C#0AD")
    return fail("PDF names were not escaped correctly");

  const std::vector<long> empty_widths;
  if (!paddlefish::util::vector_to_string(empty_widths.data(),
                                          empty_widths.size()).empty())
    return fail("An empty vector was not formatted as an empty string");

  paddlefish::Font not_embedded(paddlefish::Font::Type::TRUE_TYPE, ttf,
                                NOT_EMBEDDED);
  if (!not_embedded.get_font_program().empty())
    return fail("A non-embedded font must not return a font program");

  {
    std::vector<uint16_t> cps;
    const std::string sample = "ABC .PaddlefishPDF!";
    for (size_t i = 0; i < sample.size(); ++i)
      cps.push_back(static_cast<unsigned char>(sample[i]));

    const std::string subset = ttf->get_subset_program(cps);
    if (subset.empty())
      return fail("Subset program is empty");
    if (subset.size() >= program.size())
      return fail("Subset program was not smaller than original");

    // The directory must declare the real length of every table. The writer
    // pads each table to a 4-byte boundary so that the offsets stay aligned,
    // but that padding is not part of the table: readers that trust the
    // declared length, such as Ghostscript, reject a loca table that looks
    // longer than (numGlyphs + 1) * entry size.
    if (subset.size() < 12)
      return fail("Subset font is too small for a table directory");
    const uint16_t table_count = read_u16(subset, 4);
    if (table_count == 0 ||
        12u + 16u * static_cast<size_t>(table_count) > subset.size())
      return fail("Subset font has an invalid table count");

    size_t loca_length = 0;
    size_t head_offset = 0, head_length = 0;
    size_t maxp_offset = 0, maxp_length = 0;
    for (uint16_t i = 0; i < table_count; ++i)
    {
      const size_t record = 12 + 16u * static_cast<size_t>(i);
      const uint32_t offset = read_u32(subset, record + 8);
      const uint32_t length = read_u32(subset, record + 12);
      if ((offset % 4) != 0)
        return fail("A subset table is not 4-byte aligned");
      if (length == 0 || offset > subset.size() ||
          length > subset.size() - offset)
        return fail("A subset table length exceeds the font");
      // The bytes up to the next 4-byte boundary are padding and must be
      // zero, otherwise the declared length would be lying in the other
      // direction.
      const size_t padded = (static_cast<size_t>(offset) + length + 3) &
                            ~static_cast<size_t>(3);
      for (size_t p = static_cast<size_t>(offset) + length;
           p < padded && p < subset.size(); ++p)
        if (subset[p] != '\0')
          return fail("A subset table is followed by non-zero padding");

      const std::string tag = subset.substr(record, 4);
      if (tag == "loca")
      {
        loca_length = length;
      }
      else if (tag == "head")
      {
        head_offset = offset;
        head_length = length;
      }
      else if (tag == "maxp")
      {
        maxp_offset = offset;
        maxp_length = length;
      }
    }

    if (loca_length == 0 || head_length < 54 || maxp_length < 6)
      return fail("The subset font lost a required table");

    const uint16_t num_glyphs = read_u16(subset, maxp_offset + 4);
    const uint16_t loc_format = read_u16(subset, head_offset + 50);
    if (loc_format > 1)
      return fail("The subset font has an invalid indexToLocFormat");
    const size_t expected_loca =
      (static_cast<size_t>(num_glyphs) + 1) * (loc_format ? 4u : 2u);
    if (loca_length != expected_loca)
      return fail("The subset loca table has the wrong length");

    const std::filesystem::path subset_path =
      std::filesystem::temp_directory_path() / "paddlefish-subset-font.ttf";
    std::ofstream subset_out(subset_path, std::ios::binary | std::ios::trunc);
    subset_out.write(subset.data(), static_cast<std::streamsize>(subset.size()));
    subset_out.close();
    if (!subset_out)
      return fail("Unable to write subset font");

    paddlefish::TrueTypeFontPtr subset_font;
    try
    {
      subset_font = paddlefish::TrueTypeFontPtr(new paddlefish::TrueTypeFont(subset_path));
    }
    catch (const std::exception &e)
    {
      std::filesystem::remove(subset_path, error);
      return fail(std::string("Subset font could not be loaded: ") + e.what());
    }
    std::filesystem::remove(subset_path, error);

    if (subset_font->get_glyph_index('A') == 0 || subset_font->get_glyph_index('B') == 0)
      return fail("Subset font lost required glyphs");
    if (subset_font->get_glyph_index('Q') != 0)
      return fail("Subset font unexpectedly kept an unused glyph");

    long subset_widths[2] = {0, 0};
    subset_font->get_widths('A', 'B', subset_widths);
    if (subset_widths[0] <= 0 || subset_widths[1] <= 0)
      return fail("Subset font lost widths");
  }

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

  auto rejects_with_message =
    [&error](const char *file_name,
             const std::vector<unsigned char> &bytes,
             const std::string &message) -> bool
    {
      const std::filesystem::path path =
        std::filesystem::temp_directory_path() / file_name;
      const bool written = write_bytes(path, bytes);
      const bool threw = written && throws_with_message(path, message);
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

  std::vector<unsigned char> otto(expected.begin(), expected.end());
  otto[0] = 'O';
  otto[1] = 'T';
  otto[2] = 'T';
  otto[3] = 'O';
  if (!rejects_with_message("paddlefish-cff-font.ttf", otto,
                            "CFF outlines are not supported"))
    return fail("A CFF-based OpenType font did not throw the expected error");

  std::vector<unsigned char> typ1(expected.begin(), expected.end());
  typ1[0] = 't';
  typ1[1] = 'y';
  typ1[2] = 'p';
  typ1[3] = '1';
  if (!rejects_with_message("paddlefish-typ1-font.ttf", typ1,
                            "Type 1 outlines are not supported"))
    return fail("A PostScript-outline font did not throw the expected error");

  // Subset embedding through Document API should produce smaller FontFile2.
  {
    const std::string font_path = std::string(PADDLEFISH_TEST_FONT);
    paddlefish::TrueTypeFontPtr ttf(new paddlefish::TrueTypeFont(font_path));
    const std::size_t full_size = ttf->get_font_size();

    paddlefish::DocumentPtr doc_full(new paddlefish::Document());
    paddlefish::PagePtr p1(new paddlefish::Page());
    unsigned fid_full = doc_full->add_truetype_font(ttf, EMBEDDED_FONT);
    p1->add_text(fid_full, 12, 10, 10, "ABC");
    doc_full->push_back_page(p1);
    std::ostringstream full_out;
    doc_full->to_stream(full_out);
    const std::string full_pdf = full_out.str();

    paddlefish::DocumentPtr doc_sub(new paddlefish::Document());
    paddlefish::PagePtr p2(new paddlefish::Page());
    unsigned fid_sub = doc_sub->add_truetype_font(ttf, SUBSET);
    p2->add_text(fid_sub, 12, 10, 10, "ABC");
    doc_sub->push_back_page(p2);
    std::ostringstream sub_out;
    doc_sub->to_stream(sub_out);
    const std::string sub_pdf = sub_out.str();

    if (!(sub_pdf.size() < full_pdf.size()))
      return fail("subset PDF should be smaller than full-font PDF");
    if (full_pdf.find("/FontFile2") == std::string::npos)
      return fail("full PDF missing /FontFile2");
    if (sub_pdf.find("/FontFile2") == std::string::npos)
      return fail("subset PDF missing /FontFile2");
    if (sub_pdf.find("+OpenSans") == std::string::npos && sub_pdf.find("+") == std::string::npos)
      return fail("subset PDF missing subset tag prefix");
    if (full_size <= 1000)
      return fail("unexpected font size");
  }

  // Subset embedding for a Type0/CIDFontType2 (Identity-H, map=true) font.
  {
    const std::string font_path = std::string(PADDLEFISH_TEST_FONT);
    paddlefish::TrueTypeFontPtr ttf(new paddlefish::TrueTypeFont(font_path));

    paddlefish::DocumentPtr doc_full(new paddlefish::Document());
    paddlefish::PagePtr p1(new paddlefish::Page());
    auto t2_full = doc_full->add_type2_cid_font(ttf, EMBEDDED_FONT);
    unsigned fid_full = doc_full->add_type0_font(t2_full);
    p1->add_text(fid_full, 12, 10, 10, "ABC", true);
    doc_full->push_back_page(p1);
    std::ostringstream full_out;
    doc_full->to_stream(full_out);
    const std::string full_pdf = full_out.str();

    paddlefish::DocumentPtr doc_sub(new paddlefish::Document());
    paddlefish::PagePtr p2(new paddlefish::Page());
    auto t2_sub = doc_sub->add_type2_cid_font(ttf, SUBSET);
    unsigned fid_sub = doc_sub->add_type0_font(t2_sub);
    p2->add_text(fid_sub, 12, 10, 10, "ABC", true);
    doc_sub->push_back_page(p2);
    std::ostringstream sub_out;
    doc_sub->to_stream(sub_out);
    const std::string sub_pdf = sub_out.str();

    if (!(sub_pdf.size() < full_pdf.size()))
      return fail("CID subset PDF should be smaller than full-font PDF");
    if (sub_pdf.find("/Subtype /Type0") == std::string::npos)
      return fail("CID subset PDF missing Type0 font");
    if (sub_pdf.find("/CIDFontType2") == std::string::npos)
      return fail("CID subset PDF missing CIDFontType2 font");
    if (sub_pdf.find("/CIDToGIDMap") == std::string::npos)
      return fail("CID subset PDF missing CIDToGIDMap");
    if (sub_pdf.find("/FontFile2") == std::string::npos)
      return fail("CID subset PDF missing FontFile2");
    if (sub_pdf.find("+OpenSans") == std::string::npos && sub_pdf.find("+") == std::string::npos)
      return fail("CID subset PDF missing subset tag prefix");
  }

  // A subset font with no recorded usage should still serialize.
  {
    const std::string font_path = std::string(PADDLEFISH_TEST_FONT);
    paddlefish::TrueTypeFontPtr ttf(new paddlefish::TrueTypeFont(font_path));

    paddlefish::DocumentPtr doc(new paddlefish::Document());
    paddlefish::PagePtr p(new paddlefish::Page());
    unsigned fid = doc->add_truetype_font(ttf, SUBSET);
    (void)fid;
    doc->push_back_page(p);
    std::ostringstream out;
    doc->to_stream(out);
    const std::string pdf = out.str();

    if (pdf.find("/FontFile2") == std::string::npos)
      return fail("unused subset PDF missing FontFile2");
    if (pdf.find("+OpenSans") == std::string::npos && pdf.find("+") == std::string::npos)
      return fail("unused subset PDF missing subset tag prefix");
  }

  // Composite glyph closure: a decomposed character should still subset/load.
  {
    const std::string font_path = std::string(PADDLEFISH_TEST_FONT);
    paddlefish::TrueTypeFontPtr ttf(new paddlefish::TrueTypeFont(font_path));

    std::string subset = ttf->get_subset_program({0x00C5}); // Aring (composite in many fonts)
    if (subset.empty())
      return fail("Composite subset program is empty");

    std::filesystem::path tmp = std::filesystem::temp_directory_path() /
      "paddlefish-composite.ttf";
    std::ofstream out(tmp, std::ios::binary);
    if (!out.good())
      return fail("Could not write composite subset font");
    out.write(subset.data(), static_cast<std::streamsize>(subset.size()));
    out.close();

    try
    {
      paddlefish::TrueTypeFont subset_font(tmp.string());
      if (subset_font.get_glyph_index(0x00C5) == 0)
      {
        std::filesystem::remove(tmp);
        return fail("Composite subset lost mapped glyph for U+00C5");
      }
    }
    catch (const std::exception &e)
    {
      std::filesystem::remove(tmp);
      return fail(std::string("Composite subset font did not load: ") + e.what());
    }

    std::filesystem::remove(tmp);
  }

  // Requesting a code point outside BMP/simple cmap range should not crash.
  {
    const std::string font_path = std::string(PADDLEFISH_TEST_FONT);
    paddlefish::TrueTypeFontPtr ttf(new paddlefish::TrueTypeFont(font_path));
    std::string subset = ttf->get_subset_program({0xFFFF});
    if (subset.empty())
      return fail("Subset for unmapped code point should still produce a font (at least .notdef/space fallback path)");
  }

  // Unmapped code point should not break subset generation and should map to .notdef.
  {
    const std::string font_path = std::string(PADDLEFISH_TEST_FONT);
    paddlefish::TrueTypeFontPtr ttf(new paddlefish::TrueTypeFont(font_path));

    // 0x0001 is a control code point that Open Sans does not map to a glyph.
    if (ttf->get_glyph_index(0x0001) != 0)
      return fail("Expected U+0001 to be unmapped in test font");

    std::string subset = ttf->get_subset_program({0x0001, 'A'});
    std::filesystem::path tmp = std::filesystem::temp_directory_path() /
      "paddlefish-unmapped-subset.ttf";
    std::ofstream out(tmp, std::ios::binary);
    out.write(subset.data(), static_cast<std::streamsize>(subset.size()));
    out.close();

    paddlefish::TrueTypeFont subset_font(tmp.string());
    if (subset_font.get_glyph_index(0x0001) != 0)
    {
      std::filesystem::remove(tmp);
      return fail("Unmapped code point should map to .notdef in subset");
    }
    if (subset_font.get_glyph_index(static_cast<uint16_t>('A')) == 0)
    {
      std::filesystem::remove(tmp);
      return fail("Mapped code point lost in subset containing unmapped code point");
    }
    std::filesystem::remove(tmp);
  }

  // CID subset map should remap used code points to non-zero subset glyph IDs.
  {
    std::vector<uint16_t> cps = {static_cast<uint16_t>('A')};
    std::vector<uint16_t> gids = {static_cast<uint16_t>(1)};
    const std::string cid_map = paddlefish::cid_to_gid::create_subset_map(cps, gids);

    const size_t idx = static_cast<size_t>('A') * 2;
    if (cid_map.size() <= idx + 1)
      return fail("CIDToGIDMap too small for mapped code point");
    const uint16_t gid = static_cast<uint16_t>(
      (static_cast<unsigned char>(cid_map[idx]) << 8) |
      static_cast<unsigned char>(cid_map[idx + 1]));
    if (gid != 1)
      return fail("CIDToGIDMap did not map used code point to expected subset glyph");
  }

  // Same subset font used across pages and serialized twice should remain stable.
  {
    const std::string font_path = std::string(PADDLEFISH_TEST_FONT);
    paddlefish::TrueTypeFontPtr ttf(new paddlefish::TrueTypeFont(font_path));

    paddlefish::DocumentPtr doc(new paddlefish::Document());
    unsigned fid = doc->add_truetype_font(ttf, SUBSET);

    paddlefish::PagePtr p1(new paddlefish::Page());
    p1->add_text(fid, 12, 10, 10, "AB");
    doc->push_back_page(p1);

    paddlefish::PagePtr p2(new paddlefish::Page());
    p2->add_text(fid, 12, 10, 30, "BC");
    doc->push_back_page(p2);

    std::ostringstream out1;
    doc->to_stream(out1);
    const std::string pdf1 = out1.str();
    std::ostringstream out2;
    doc->to_stream(out2);
    const std::string pdf2 = out2.str();

    if (pdf1.empty() || pdf2.empty())
      return fail("Multi-page subset serialization produced empty output");
    if (pdf1.find("/FontFile2") == std::string::npos || pdf2.find("/FontFile2") == std::string::npos)
      return fail("Multi-page subset serialization missing FontFile2");
    // Second serialization should also produce a valid-looking PDF.
    if (pdf2.find("%%EOF") == std::string::npos)
      return fail("Repeated serialization of subset document missing EOF");

  }

  return 0;
}

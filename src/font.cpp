// Copyright (c) 2017-2023 Luis Peñaranda. All rights reserved.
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

#include <paddlefish/font.h>
#include <paddlefish/truetype.h>
#include <paddlefish/util.h>

#include <atomic>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace paddlefish {

Font::Font(const std::string &name):
  type(Type::STANDARD_TYPE_1),
  base_font(name) {}

Font::Font(Type font_type, const TrueTypeFontPtr font, unsigned embed)
:
  type(font_type),
  base_font(font->get_font_name()),
  base_font_tag(generate_tag()),
  ttf(font),
  first_char(ttf->get_first_char()),
  last_char(ttf->get_last_char()),
  scale(ttf->get_scale()),
  widths_ref(0),
  font_descriptor_ref(0),
  font_file_ref(0),
  embedding(embed)
{
PADDLEFISH_ONLY_TRUETYPE(
  if (font_type != Font::Type::TRUE_TYPE && type != Font::Type::CID_TYPE_2)
    throw std::runtime_error("The font type must be TRUE_TYPE or CID_TYPE_2");

  ttf->get_bbox(font_bbox.data());

  font_bbox[0] *= scale;
  font_bbox[1] *= scale;
  font_bbox[2] *= scale;
  font_bbox[3] *= scale;

  double line_gap;
  ttf->get_vmetrics(&ascent, &descent, &line_gap);
  ascent *= scale;
  descent *= scale;
  line_gap *= scale;
  leading = ascent - descent + line_gap;

  flags = ttf->get_flags();
  italic_angle = ttf->get_italic_angle();
  cap_height = ttf->get_cap_height() * scale;
  stem_v = ttf->get_stemv();
)
}

const std::string Font::generate_tag()
{
  static std::atomic<unsigned long> next_tag{0};

  unsigned long value = next_tag.fetch_add(1);
  std::string tag(6, 'A');

  for (std::size_t i = tag.size(); i > 0; --i)
  {
    tag[i - 1] = static_cast<char>('A' + value % 26);
    value /= 26;
  }

  return tag;
}

void Font::mark_used_chars(const std::string &chars)
{
  for (size_t i = 0; i < chars.size(); ++i)
    used_chars[static_cast<unsigned char>(chars[i])] = true;
}

std::vector<uint16_t> Font::get_used_code_points() const
{
  std::vector<uint16_t> cps;
  bool has_use = false;
  for (unsigned i = 0; i < used_chars.size(); ++i)
  {
    if (used_chars[i])
    {
      cps.push_back(static_cast<uint16_t>(i));
      has_use = true;
    }
  }
  if (!has_use)
  {
    // Keep a minimal valid subset if nothing was tracked.
    cps.push_back(static_cast<uint16_t>(' '));
  }
  return cps;
}

void Font::ensure_subset_built() const
{
  if (subset_built)
    return;
  if (embedding != SUBSET || !ttf)
  {
    subset_built = true;
    return;
  }
  rebuild_subset();
}

void Font::rebuild_subset() const
{
PADDLEFISH_ONLY_TRUETYPE(
  if (embedding != SUBSET || !ttf)
    return;
  subset_code_points = get_used_code_points();
  subset_program_cache = ttf->get_subset_program(subset_code_points);

  // Build mapping code point -> glyph id in the subset program.
  subset_glyph_ids.assign(subset_code_points.size(), 0);
  std::vector<uint16_t> glyph_list;
  glyph_list.push_back(0);
  std::vector<unsigned char> seen;
  uint16_t max_gid = 0;
  std::vector<uint16_t> old_gids(subset_code_points.size(), 0);
  for (size_t i = 0; i < subset_code_points.size(); ++i)
  {
    old_gids[i] = ttf->get_glyph_index(subset_code_points[i]);
    if (old_gids[i] > max_gid) max_gid = old_gids[i];
  }
  seen.assign(static_cast<size_t>(max_gid) + 1, 0);
  seen[0] = 1;
  for (size_t i = 0; i < old_gids.size(); ++i)
  {
    uint16_t gid = old_gids[i];
    if (gid == 0) continue;
    if (gid >= seen.size()) seen.resize(static_cast<size_t>(gid) + 1, 0);
    if (!seen[gid])
    {
      seen[gid] = 1;
      glyph_list.push_back(gid);
    }
  }
  std::vector<uint16_t> old_to_new(static_cast<size_t>(max_gid) + 1, 0);
  for (size_t i = 0; i < glyph_list.size(); ++i)
  {
    uint16_t gid = glyph_list[i];
    if (gid >= old_to_new.size()) old_to_new.resize(static_cast<size_t>(gid) + 1, 0);
    old_to_new[gid] = static_cast<uint16_t>(i);
  }
  for (size_t i = 0; i < subset_code_points.size(); ++i)
  {
    uint16_t gid = old_gids[i];
    subset_glyph_ids[i] = (gid < old_to_new.size()) ? old_to_new[gid] : 0;
  }
  subset_built = true;
)
}

uint16_t Font::get_subset_glyph_id(uint16_t code_point) const
{
  if (embedding != SUBSET)
  {
    return ttf ? ttf->get_glyph_index(code_point) : 0;
  }
  ensure_subset_built();
  for (size_t i = 0; i < subset_code_points.size(); ++i)
    if (subset_code_points[i] == code_point)
      return subset_glyph_ids[i];
  return 0;
}

std::string Font::get_widths() const
{
PADDLEFISH_ONLY_TRUETYPE(
  // Construct an array of integers specifying the widths of all the glyphs in
  // the range [first_char, last_char].
  std::string widths_str("[ ");

  if (last_char >= first_char)
  {
    const std::size_t width_count =
      static_cast<std::size_t>(last_char) - first_char + 1;
    std::vector<long> widths(width_count);

    ttf->get_widths(first_char, last_char, widths.data());

    for (std::size_t i = 0; i < width_count; ++i)
      widths[i] = (long)nearbyint((long double)widths[i] * scale);

    switch (type)
    {
      case Type::TRUE_TYPE:
        widths_str += util::vector_to_string(widths.data(), widths.size());
        break;

      case Type::CID_TYPE_2:
      {
        // Emit ranges of equal widths. Use format 2 for two or more consecutive
        // CIDs and format 1 for isolated widths. Zero-width entries can be
        // omitted because the default width is zero.
        for (std::size_t c = first_char; c <= last_char; )
        {
          const long width = widths[c - first_char];

          if (width == 0)
          {
            ++c;
            continue;
          }

          std::size_t range_end = c;
          while (range_end < last_char &&
                 widths[range_end + 1 - first_char] == width)
          {
            ++range_end;
          }

          if (range_end > c)
          {
            widths_str += util::to_str(c) + " " +
              util::to_str(range_end) + " " +
              util::to_str(width) + " ";
          }
          else
          {
            widths_str += util::to_str(c) + " [ " +
              util::to_str(width) + " ] ";
          }

          c = range_end + 1;
        }

        break;
      }

      default:
        break;
    }
  }

  widths_str += ']';

  return util::split_string(widths_str, 80);
)
}

const std::string Font::get_font_descriptor() const
{
PADDLEFISH_ONLY_TRUETYPE(
  std::string fd = ("<< /Type /FontDescriptor\n   /FontName /");

  fd += util::format_name(get_name()) +
    "\n   /Flags " + util::to_str(flags) +
    "\n   /FontBBox [ " + util::vector_to_string(font_bbox.data(),
                                                font_bbox.size()) +
    " ]\n   /ItalicAngle " + util::to_str(italic_angle) +
    "\n   /Ascent " + util::to_str(ascent) +
    "\n   /Descent " + util::to_str(descent) +
    "\n   /Leading " + util::to_str(leading) +
    "\n   /CapHeight " + util::to_str(cap_height) +
    "\n   /StemV " + util::to_str(stem_v) + "\n";

  if (embedding != NOT_EMBEDDED &&
      (type == Type::TRUE_TYPE || type == Type::CID_TYPE_2))
  {
    fd += "   /FontFile2 " + util::to_str(font_file_ref) + " 0 R\n";
  }

  fd += ">>";

  return fd;
)
}

const std::string Font::get_file_name() const
{
  return ttf ? ttf->get_file_name() : std::string();
}

const std::string Font::get_font_program() const
{
PADDLEFISH_ONLY_TRUETYPE(
  if (embedding == NOT_EMBEDDED || !ttf)
    return std::string();

  if (embedding == SUBSET)
  {
    ensure_subset_built();
    return subset_program_cache;
  }

  const unsigned char *data = ttf->get_font_data();
  const std::size_t size = ttf->get_font_size();
  if (!data || size == 0)
    return std::string();

  return std::string(reinterpret_cast<const char*>(data), size);
)
}

const std::string Font::get_contents() const
{
  std::string contents = std::string("<< /Type /Font\n   /BaseFont /");

  // Not sure whether spaces in the name must be converted to #20 or removed.
  // For multiple master fonts (PDF standard 1.4, page 320), spaces must be
  // converted to underscores.
  contents += util::format_name(get_name()) + "\n";

  switch(type)
  {
    case Type::STANDARD_TYPE_1:
      contents += "   /Subtype /Type1\n   /Encoding /WinAnsiEncoding\n";
      break;

    case Type::TRUE_TYPE:
      contents += ("   /Subtype /TrueType\n   /FirstChar " +
        util::to_str(first_char) + "\n   /LastChar " +
        util::to_str(last_char) + "\n   /Widths " +
        util::to_str(widths_ref) + " 0 R\n   /FontDescriptor " +
        util::to_str(font_descriptor_ref) +
        " 0 R\n   /Encoding /WinAnsiEncoding\n");
      break;

    case Type::CID_TYPE_2:
      contents += ("   /Subtype /CIDFontType2\n   /W " +
        util::to_str(widths_ref) + " 0 R\n   /FontDescriptor " +
        util::to_str(font_descriptor_ref) +
        " 0 R\n   /CIDSystemInfo << /Registry (Adobe)\n" +
        "                     /Ordering (Identity)\n" +
        "                     /Supplement 0 >>\n   /CIDToGIDMap " +
        (map_ref ? util::to_str(map_ref) + " 0 R\n" : "/Identity\n"));
      break;

    default:
      break;
  }
  contents += ">>";

  return contents;
}

std::string Font::get_name() const
{
  if (embedding == SUBSET)
    return base_font_tag + "-" + base_font;
  else
    return base_font;
}
} // namespace paddlefish

// vim: ts=2:sw=2:expandtab

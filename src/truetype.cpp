// Copyright (c) 2022-2023 Luis Peñaranda. All rights reserved.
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

#include <paddlefish/truetype.h>

#include <algorithm>
#include <cstdint>
#include <limits>
#include <memory>
#include <string>
#include <system_error>
#include <utility>

// The following only expands to the implementation of the functions of the
// STB TrueType library.
#ifdef PADDLEFISH_USE_STB_TRUETYPE
#define STB_TRUETYPE_IMPLEMENTATION
#include <stb_truetype.h>
#endif

#ifdef PADDLEFISH_USE_STB_TRUETYPE
namespace {

bool read_u16(const unsigned char *data, size_t size, size_t offset,
              uint16_t &value)
{
  if (offset > size || size - offset < 2)
    return false;

  value = static_cast<uint16_t>(
    (static_cast<unsigned int>(data[offset]) << 8) |
    static_cast<unsigned int>(data[offset + 1]));

  return true;
}

bool read_u32(const unsigned char *data, size_t size, size_t offset,
              uint32_t &value)
{
  if (offset > size || size - offset < 4)
    return false;

  value =
    (static_cast<uint32_t>(data[offset]) << 24) |
    (static_cast<uint32_t>(data[offset + 1]) << 16) |
    (static_cast<uint32_t>(data[offset + 2]) << 8) |
    static_cast<uint32_t>(data[offset + 3]);

  return true;
}

void append_utf8(std::string &result, unsigned int code_point)
{
  if (code_point < 0x80)
  {
    result += static_cast<char>(code_point);
  }
  else if (code_point < 0x800)
  {
    result += static_cast<char>(0xc0 | (code_point >> 6));
    result += static_cast<char>(0x80 | (code_point & 0x3f));
  }
  else if (code_point < 0x10000)
  {
    result += static_cast<char>(0xe0 | (code_point >> 12));
    result += static_cast<char>(0x80 | ((code_point >> 6) & 0x3f));
    result += static_cast<char>(0x80 | (code_point & 0x3f));
  }
  else
  {
    result += static_cast<char>(0xf0 | (code_point >> 18));
    result += static_cast<char>(0x80 | ((code_point >> 12) & 0x3f));
    result += static_cast<char>(0x80 | ((code_point >> 6) & 0x3f));
    result += static_cast<char>(0x80 | (code_point & 0x3f));
  }
}

std::string utf16be_to_utf8(const unsigned char *data, size_t length)
{
  std::string result;

  for (size_t i = 0; i + 1 < length; i += 2)
  {
    unsigned int code_point =
      (static_cast<unsigned int>(data[i]) << 8) |
      static_cast<unsigned int>(data[i + 1]);

    if (code_point >= 0xd800 && code_point <= 0xdbff)
    {
      if (i + 3 < length)
      {
        const unsigned int low =
          (static_cast<unsigned int>(data[i + 2]) << 8) |
          static_cast<unsigned int>(data[i + 3]);

        if (low >= 0xdc00 && low <= 0xdfff)
        {
          code_point =
            0x10000 + ((code_point - 0xd800) << 10) + (low - 0xdc00);
          i += 2;
        }
        else
        {
          code_point = 0xfffd;
        }
      }
      else
      {
        code_point = 0xfffd;
      }
    }
    else if (code_point >= 0xdc00 && code_point <= 0xdfff)
    {
      code_point = 0xfffd;
    }

    append_utf8(result, code_point);
  }

  return result;
}

std::string decode_name_string(const unsigned char *data, size_t length,
                               uint16_t platform_id, uint16_t encoding_id)
{
  if (platform_id == STBTT_PLATFORM_ID_UNICODE ||
      platform_id == STBTT_PLATFORM_ID_MICROSOFT)
    return utf16be_to_utf8(data, length);

  if (platform_id == STBTT_PLATFORM_ID_ISO ||
      (platform_id == STBTT_PLATFORM_ID_MAC &&
       encoding_id == STBTT_MAC_EID_ROMAN))
  {
    std::string result;
    for (size_t i = 0; i < length; ++i)
      append_utf8(result, data[i]);
    return result;
  }

  return std::string(reinterpret_cast<const char *>(data), length);
}

int name_id_score(uint16_t name_id)
{
  switch (name_id)
  {
    case 6: return 4000; // PostScript name.
    case 4: return 3000; // Full name.
    case 16: return 2000; // Typographic family name.
    case 1: return 1000; // Family name.
    default: return -1;
  }
}

int platform_score(uint16_t platform_id, uint16_t encoding_id,
                   uint16_t language_id)
{
  if (platform_id == STBTT_PLATFORM_ID_MICROSOFT)
  {
    int score = 0;

    if (encoding_id == STBTT_MS_EID_UNICODE_BMP ||
        encoding_id == STBTT_MS_EID_UNICODE_FULL)
      score += 300;
    else if (encoding_id == STBTT_MS_EID_SYMBOL)
      score += 150;
    else
      return -1;

    if (language_id == STBTT_MS_LANG_ENGLISH)
      score += 100;
    else if ((language_id & 0x03ff) == 0x0009)
      score += 50;

    return score;
  }

  if (platform_id == STBTT_PLATFORM_ID_UNICODE)
    return 250;

  if (platform_id == STBTT_PLATFORM_ID_MAC)
  {
    if (encoding_id != STBTT_MAC_EID_ROMAN)
      return -1;

    return language_id == 0 ? 150 : 100;
  }

  if (platform_id == STBTT_PLATFORM_ID_ISO)
    return 10;

  return -1;
}

bool find_name_table(const stbtt_fontinfo &font_info, size_t file_size,
                     size_t &name_offset, size_t &name_length)
{
  const unsigned char *data = font_info.data;
  const size_t font_start = static_cast<size_t>(font_info.fontstart);

  uint16_t table_count = 0;
  if (!read_u16(data, file_size, font_start + 4, table_count))
    return false;

  const size_t table_directory = font_start + 12;

  for (uint16_t i = 0; i < table_count; ++i)
  {
    const size_t record = table_directory + 16 * static_cast<size_t>(i);

    if (record > file_size || file_size - record < 16)
      return false;

    if (data[record] == 'n' && data[record + 1] == 'a' &&
        data[record + 2] == 'm' && data[record + 3] == 'e')
    {
      uint32_t offset = 0;
      uint32_t length = 0;

      if (!read_u32(data, file_size, record + 8, offset) ||
          !read_u32(data, file_size, record + 12, length))
        return false;

      if (offset > file_size || length > file_size - offset)
        return false;

      name_offset = offset;
      name_length = length;
      return true;
    }
  }

  return false;
}

std::string font_name_from_table(const stbtt_fontinfo &font_info,
                                 size_t file_size)
{
  size_t name_offset = 0;
  size_t name_length = 0;

  if (!find_name_table(font_info, file_size, name_offset, name_length))
    return "";

  const unsigned char *data = font_info.data;

  if (name_length < 6)
    return "";

  uint16_t record_count = 0;
  uint16_t strings_offset = 0;

  if (!read_u16(data, file_size, name_offset + 2, record_count) ||
      !read_u16(data, file_size, name_offset + 4, strings_offset))
    return "";

  if (strings_offset > name_length)
    return "";

  const size_t record_base = name_offset + 6;
  const size_t strings_base = name_offset + strings_offset;

  int best_score = -1;
  std::string best_name;

  for (uint16_t i = 0; i < record_count; ++i)
  {
    const size_t record = record_base + 12 * static_cast<size_t>(i);

    if (record > name_offset + name_length ||
        name_offset + name_length - record < 12)
      break;

    uint16_t platform_id = 0;
    uint16_t encoding_id = 0;
    uint16_t language_id = 0;
    uint16_t name_id = 0;
    uint16_t string_length = 0;
    uint16_t string_offset = 0;

    if (!read_u16(data, file_size, record, platform_id) ||
        !read_u16(data, file_size, record + 2, encoding_id) ||
        !read_u16(data, file_size, record + 4, language_id) ||
        !read_u16(data, file_size, record + 6, name_id) ||
        !read_u16(data, file_size, record + 8, string_length) ||
        !read_u16(data, file_size, record + 10, string_offset))
      break;

    const int name_score = name_id_score(name_id);
    if (name_score < 0)
      continue;

    const int platform_value = platform_score(platform_id, encoding_id,
                                              language_id);
    if (platform_value < 0)
      continue;

    const int score = name_score + platform_value;
    if (score <= best_score)
      continue;

    if (string_offset > name_length - strings_offset ||
        string_length > name_length - strings_offset - string_offset)
      continue;

    std::string name =
      decode_name_string(data + strings_base + string_offset, string_length,
                         platform_id, encoding_id);

    while (!name.empty() && name.back() == '\0')
      name.pop_back();

    if (name.empty())
      continue;

    best_score = score;
    best_name = name;
  }

  return best_name;
}

constexpr uint32_t make_tag(char a, char b, char c, char d)
{
  return (static_cast<uint32_t>(static_cast<unsigned char>(a)) << 24) |
    (static_cast<uint32_t>(static_cast<unsigned char>(b)) << 16) |
    (static_cast<uint32_t>(static_cast<unsigned char>(c)) << 8) |
    static_cast<uint32_t>(static_cast<unsigned char>(d));
}

constexpr uint32_t tag_cff = make_tag('C', 'F', 'F', ' ');
constexpr uint32_t tag_cff2 = make_tag('C', 'F', 'F', '2');
constexpr uint32_t tag_cmap = make_tag('c', 'm', 'a', 'p');
constexpr uint32_t tag_glyf = make_tag('g', 'l', 'y', 'f');
constexpr uint32_t tag_head = make_tag('h', 'e', 'a', 'd');
constexpr uint32_t tag_hhea = make_tag('h', 'h', 'e', 'a');
constexpr uint32_t tag_hmtx = make_tag('h', 'm', 't', 'x');
constexpr uint32_t tag_loca = make_tag('l', 'o', 'c', 'a');
constexpr uint32_t tag_maxp = make_tag('m', 'a', 'x', 'p');
constexpr uint32_t tag_os2 = make_tag('O', 'S', '/', '2');
constexpr uint32_t tag_otto = make_tag('O', 'T', 'T', 'O');
constexpr uint32_t tag_post = make_tag('p', 'o', 's', 't');
constexpr uint32_t tag_true = make_tag('t', 'r', 'u', 'e');
constexpr uint32_t tag_ttcf = make_tag('t', 't', 'c', 'f');
constexpr uint32_t tag_typ1 = make_tag('t', 'y', 'p', '1');

struct TableRange
{
  uint32_t offset = 0;
  uint32_t length = 0;
  bool present = false;
};

struct SfntTables
{
  TableRange cff;
  TableRange cmap;
  TableRange glyf;
  TableRange head;
  TableRange hhea;
  TableRange hmtx;
  TableRange loca;
  TableRange maxp;
  TableRange os2;
  TableRange post;
};

// Values taken from the tables that do not require STB to interpret. They
// provide the font descriptor fields that STB does not expose.
struct FontMetadata
{
  bool unicode_cmap = false;
  bool italic = false;
  bool bold = false;
  bool fixed_pitch = false;
  int weight_class = 400;
  int cap_height = 0;
  double italic_angle = 0;
};

bool range_within(std::size_t offset, std::size_t length, std::size_t size)
{
  return offset <= size && length <= size - offset;
}

bool is_sfnt_signature(uint32_t signature)
{
  // Match the signatures accepted by STB so that their sfnt directories can be
  // parsed. OTTO and typ1 fonts use PostScript outlines and are rejected by
  // validate_required_tables(): paddlefish embeds only TrueType (glyf)
  // outlines as a FontFile2 stream.
  return signature == 0x00010000u || signature == 0x31000000u ||
    signature == tag_true || signature == tag_otto || signature == tag_typ1;
}

bool validate_cmap_subtable(const unsigned char *data, std::size_t size,
                            std::size_t subtable, std::size_t available,
                            std::string &error)
{
  uint16_t format = 0;
  if (available < 2 || !read_u16(data, size, subtable, format))
  {
    error = "invalid cmap subtable";
    return false;
  }

  if (format == 0)
  {
    uint16_t length = 0;
    if (available < 6 || !read_u16(data, size, subtable + 2, length) ||
        length < 6 || length > available)
    {
      error = "invalid cmap format 0 subtable";
      return false;
    }
  }
  else if (format == 4)
  {
    if (available < 16)
    {
      error = "invalid cmap format 4 subtable";
      return false;
    }

    uint16_t seg_count_x2 = 0;
    uint16_t search_range = 0;
    uint16_t entry_selector = 0;
    uint16_t range_shift = 0;
    if (!read_u16(data, size, subtable + 6, seg_count_x2) ||
        !read_u16(data, size, subtable + 8, search_range) ||
        !read_u16(data, size, subtable + 10, entry_selector) ||
        !read_u16(data, size, subtable + 12, range_shift) ||
        seg_count_x2 == 0 || (seg_count_x2 & 1) != 0)
    {
      error = "invalid cmap format 4 header";
      return false;
    }

    const std::size_t seg_count = seg_count_x2 / 2;
    if (seg_count > (available - 16) / 8 ||
        (search_range & 1) != 0 ||
        search_range > 2 * seg_count ||
        range_shift > seg_count ||
        entry_selector > 16)
    {
      error = "invalid cmap format 4 arrays";
      return false;
    }

    const std::size_t start_count = 16 + 2 * seg_count;
    const std::size_t id_range_offset = 16 + 6 * seg_count;

    for (std::size_t i = 0; i < seg_count; ++i)
    {
      uint16_t start = 0;
      uint16_t end = 0;
      uint16_t offset = 0;
      if (!read_u16(data, size, subtable + start_count + 2 * i, start) ||
          !read_u16(data, size, subtable + 14 + 2 * i, end) ||
          !read_u16(data, size, subtable + id_range_offset + 2 * i, offset))
      {
        error = "invalid cmap format 4 segment";
        return false;
      }

      if (start > end || offset == 0)
        continue;

      const std::size_t glyph_offset =
        id_range_offset + 2 * i + offset + 2 * (end - start);
      if (glyph_offset > available || available - glyph_offset < 2)
      {
        error = "invalid cmap format 4 glyph array";
        return false;
      }
    }
  }
  else if (format == 6)
  {
    uint16_t count = 0;
    if (available < 10 || !read_u16(data, size, subtable + 8, count) ||
        count > (available - 10) / 2)
    {
      error = "invalid cmap format 6 subtable";
      return false;
    }
  }
  else if (format == 12 || format == 13)
  {
    uint32_t group_count = 0;
    if (available < 16 ||
        !read_u32(data, size, subtable + 12, group_count) ||
        group_count > (available - 16) / 12)
    {
      error = "invalid cmap format 12/13 subtable";
      return false;
    }
  }

  return true;
}

bool validate_cmap(const unsigned char *data, std::size_t size,
                   const TableRange &cmap, bool &has_unicode_encoding,
                   std::string &error)
{
  if (cmap.length < 4)
  {
    error = "invalid cmap table";
    return false;
  }

  uint16_t record_count = 0;
  if (!read_u16(data, size, cmap.offset + 2, record_count) ||
      record_count > (cmap.length - 4) / 8)
  {
    error = "invalid cmap record array";
    return false;
  }

  bool has_supported_encoding = false;
  for (std::size_t i = 0; i < record_count; ++i)
  {
    const std::size_t record = cmap.offset + 4 + 8 * i;
    uint16_t platform_id = 0;
    uint16_t encoding_id = 0;
    uint32_t offset = 0;
    if (!read_u16(data, size, record, platform_id) ||
        !read_u16(data, size, record + 2, encoding_id) ||
        !read_u32(data, size, record + 4, offset))
    {
      error = "invalid cmap encoding record";
      return false;
    }

    const bool supported =
      platform_id == STBTT_PLATFORM_ID_UNICODE ||
      (platform_id == STBTT_PLATFORM_ID_MICROSOFT &&
       (encoding_id == STBTT_MS_EID_UNICODE_BMP ||
        encoding_id == STBTT_MS_EID_UNICODE_FULL ||
        encoding_id == STBTT_MS_EID_SYMBOL));

    if (!supported)
      continue;

    if (offset > cmap.length)
    {
      error = "invalid cmap subtable offset";
      return false;
    }

    if (!validate_cmap_subtable(data, size, cmap.offset + offset,
                                cmap.length - offset, error))
      return false;

    const bool unicode =
      platform_id == STBTT_PLATFORM_ID_UNICODE ||
      (platform_id == STBTT_PLATFORM_ID_MICROSOFT &&
       (encoding_id == STBTT_MS_EID_UNICODE_BMP ||
        encoding_id == STBTT_MS_EID_UNICODE_FULL));

    has_supported_encoding = true;
    if (unicode)
      has_unicode_encoding = true;
  }

  if (!has_supported_encoding)
  {
    error = "cmap table has no supported encoding";
    return false;
  }

  return true;
}

bool validate_table_directory(const unsigned char *data, std::size_t size,
                              std::size_t font_start, SfntTables &tables,
                              std::string &error)
{
  if (!range_within(font_start, 12, size))
  {
    error = "truncated sfnt header";
    return false;
  }

  uint16_t table_count = 0;
  if (!read_u16(data, size, font_start + 4, table_count) ||
      table_count == 0)
  {
    error = "missing sfnt table directory";
    return false;
  }

  const std::size_t directory = font_start + 12;
  if (table_count > (size - directory) / 16)
  {
    error = "truncated sfnt table directory";
    return false;
  }

  for (std::size_t i = 0; i < table_count; ++i)
  {
    const std::size_t record = directory + 16 * i;
    uint32_t tag = 0;
    uint32_t offset = 0;
    uint32_t length = 0;
    if (!read_u32(data, size, record, tag) ||
        !read_u32(data, size, record + 8, offset) ||
        !read_u32(data, size, record + 12, length) ||
        !range_within(offset, length, size))
    {
      error = "invalid sfnt table record";
      return false;
    }

    TableRange *table = nullptr;
    if (tag == tag_cff || tag == tag_cff2)
      table = &tables.cff;
    else if (tag == tag_cmap)
      table = &tables.cmap;
    else if (tag == tag_glyf)
      table = &tables.glyf;
    else if (tag == tag_head)
      table = &tables.head;
    else if (tag == tag_hhea)
      table = &tables.hhea;
    else if (tag == tag_hmtx)
      table = &tables.hmtx;
    else if (tag == tag_loca)
      table = &tables.loca;
    else if (tag == tag_maxp)
      table = &tables.maxp;
    else if (tag == tag_os2)
      table = &tables.os2;
    else if (tag == tag_post)
      table = &tables.post;

    if (table && !table->present)
    {
      table->offset = offset;
      table->length = length;
      table->present = true;
    }
  }

  return true;
}

bool validate_required_tables(const unsigned char *data, std::size_t size,
                              const SfntTables &tables, uint32_t signature,
                              FontMetadata &metadata, std::string &error)
{
  // Paddlefish writes the font program as a FontFile2 stream, which only
  // supports TrueType outlines. Detect PostScript outlines by signature or by
  // the presence of a CFF table so that the error is not reported as a
  // missing glyf/loca table.
  if (signature == tag_otto || tables.cff.present)
  {
    error = "CFF outlines are not supported";
    return false;
  }
  if (signature == tag_typ1)
  {
    error = "Type 1 outlines are not supported";
    return false;
  }

  if (!tables.cmap.present)
  {
    error = "missing cmap table";
    return false;
  }
  if (!tables.head.present)
  {
    error = "missing head table";
    return false;
  }
  if (!tables.hhea.present)
  {
    error = "missing hhea table";
    return false;
  }
  if (!tables.hmtx.present)
  {
    error = "missing hmtx table";
    return false;
  }
  if (!tables.maxp.present)
  {
    error = "missing maxp table";
    return false;
  }
  if (!tables.loca.present || !tables.glyf.present)
  {
    error = "missing glyf or loca table";
    return false;
  }

  if (tables.head.length < 54)
  {
    error = "truncated head table";
    return false;
  }
  if (tables.hhea.length < 36)
  {
    error = "truncated hhea table";
    return false;
  }
  if (tables.maxp.length < 6)
  {
    error = "truncated maxp table";
    return false;
  }

  uint16_t units_per_em = 0;
  uint16_t index_to_loc_format = 0;
  uint16_t number_of_h_metrics = 0;
  uint16_t glyph_count = 0;

  if (!read_u16(data, size, tables.head.offset + 18, units_per_em) ||
      !read_u16(data, size, tables.head.offset + 50, index_to_loc_format) ||
      !read_u16(data, size, tables.hhea.offset + 34, number_of_h_metrics) ||
      !read_u16(data, size, tables.maxp.offset + 4, glyph_count) ||
      units_per_em == 0 || index_to_loc_format > 1 ||
      number_of_h_metrics == 0 || glyph_count == 0)
  {
    error = "invalid sfnt metrics";
    return false;
  }

  const std::size_t long_metrics =
    std::min<std::size_t>(number_of_h_metrics, glyph_count);
  const std::size_t hmtx_length =
    4 * long_metrics + 2 * (glyph_count - long_metrics);
  if (hmtx_length > tables.hmtx.length)
  {
    error = "truncated hmtx table";
    return false;
  }

  const std::size_t loca_entry_size = index_to_loc_format == 0 ? 2 : 4;
  const std::size_t loca_length = (glyph_count + 1) * loca_entry_size;
  if (loca_length > tables.loca.length)
  {
    error = "truncated loca table";
    return false;
  }

  uint32_t previous_offset = 0;
  for (std::size_t i = 0; i <= glyph_count; ++i)
  {
    uint32_t glyph_offset = 0;
    if (index_to_loc_format == 0)
    {
      uint16_t short_offset = 0;
      if (!read_u16(data, size, tables.loca.offset + 2 * i,
                    short_offset))
      {
        error = "invalid loca entry";
        return false;
      }
      glyph_offset = 2u * short_offset;
    }
    else if (!read_u32(data, size, tables.loca.offset + 4 * i,
                       glyph_offset))
    {
      error = "invalid loca entry";
      return false;
    }

    if (glyph_offset < previous_offset ||
        glyph_offset > tables.glyf.length ||
        (i > 0 && glyph_offset != previous_offset &&
         (previous_offset > tables.glyf.length ||
          tables.glyf.length - previous_offset < 10)))
    {
      error = "invalid loca or glyf table";
      return false;
    }

    previous_offset = glyph_offset;
  }

  return validate_cmap(data, size, tables.cmap, metadata.unicode_cmap, error);
}

void read_font_metadata(const unsigned char *data, std::size_t size,
                        const SfntTables &tables, FontMetadata &metadata)
{
  uint16_t mac_style = 0;
  if (tables.head.length >= 46 &&
      read_u16(data, size, tables.head.offset + 44, mac_style))
  {
    metadata.bold = (mac_style & 0x01) != 0;
    metadata.italic = (mac_style & 0x02) != 0;
  }

  if (tables.os2.present && tables.os2.length >= 78)
  {
    uint16_t version = 0;
    uint16_t weight = 0;
    uint16_t selection = 0;
    if (read_u16(data, size, tables.os2.offset, version) &&
        read_u16(data, size, tables.os2.offset + 4, weight) &&
        read_u16(data, size, tables.os2.offset + 62, selection))
    {
      if (weight >= 1 && weight <= 1000)
        metadata.weight_class = weight;
      if ((selection & 0x01) != 0)
        metadata.italic = true;
      if ((selection & 0x20) != 0)
        metadata.bold = true;

      // sCapHeight was added in version 2 of the OS/2 table. It is a signed
      // integer in font units.
      uint16_t cap_height = 0;
      if (version >= 2 && tables.os2.length >= 90 &&
          read_u16(data, size, tables.os2.offset + 88, cap_height))
      {
        const int value = cap_height >= 0x8000 ?
          static_cast<int>(cap_height) - 0x10000 :
          static_cast<int>(cap_height);
        if (value > 0)
          metadata.cap_height = value;
      }
    }
  }

  if (tables.post.present && tables.post.length >= 16)
  {
    uint32_t angle = 0;
    uint32_t fixed_pitch = 0;
    if (read_u32(data, size, tables.post.offset + 4, angle) &&
        read_u32(data, size, tables.post.offset + 12, fixed_pitch))
    {
      // italicAngle is a signed 16.16 fixed-point number.
      const double units = angle >= 0x80000000u ?
        static_cast<double>(angle) - 4294967296.0 :
        static_cast<double>(angle);
      metadata.italic_angle = units / 65536.0;
      metadata.fixed_pitch = fixed_pitch != 0;
    }
  }
}

bool validate_font(const unsigned char *data, std::size_t size, int index,
                   int &font_offset, FontMetadata &metadata,
                   std::string &error)
{
  if (size > static_cast<std::size_t>(std::numeric_limits<int>::max()))
  {
    error = "font file is too large";
    return false;
  }
  if (size < 12)
  {
    error = "font file is too small";
    return false;
  }

  uint32_t signature = 0;
  if (!read_u32(data, size, 0, signature))
  {
    error = "truncated font header";
    return false;
  }

  std::size_t font_start = 0;
  if (is_sfnt_signature(signature))
  {
    if (index != 0)
    {
      error = "font index is out of range";
      return false;
    }
  }
  else if (signature == tag_ttcf)
  {
    uint32_t version = 0;
    uint32_t font_count = 0;
    if (!read_u32(data, size, 4, version) ||
        (version != 0x00010000u && version != 0x00020000u) ||
        !read_u32(data, size, 8, font_count) ||
        font_count == 0 || font_count > (size - 12) / 4 ||
        index < 0 || static_cast<uint32_t>(index) >= font_count)
    {
      error = "invalid font collection header";
      return false;
    }

    uint32_t member_offset = 0;
    if (!read_u32(data, size, 12 + 4 * static_cast<std::size_t>(index),
                  member_offset) ||
        member_offset > size)
    {
      error = "invalid font collection offset";
      return false;
    }

    font_start = member_offset;
    if (!range_within(font_start, 12, size) ||
        !read_u32(data, size, font_start, signature) ||
        !is_sfnt_signature(signature))
    {
      error = "invalid font collection member";
      return false;
    }
  }
  else
  {
    error = "unrecognized font signature";
    return false;
  }

  SfntTables tables;
  if (!validate_table_directory(data, size, font_start, tables, error) ||
      !validate_required_tables(data, size, tables, signature, metadata,
                                error))
    return false;

  read_font_metadata(data, size, tables, metadata);

  font_offset = static_cast<int>(font_start);
  return true;
}

} // namespace
#endif

struct paddlefish::TrueTypeFont::Impl
{
#ifdef PADDLEFISH_USE_STB_TRUETYPE
  stbtt_fontinfo font_info{};
  FontMetadata metadata;
#endif
};

paddlefish::TrueTypeFont::TrueTypeFont(std::filesystem::path file, int index) :
file_path(std::move(file))
{
#ifdef PADDLEFISH_USE_STB_TRUETYPE
  const std::string path = file_path.generic_string();
  auto fail = [&path](const std::string &message) -> void
  {
    throw std::runtime_error(message + ": " + path);
  };

  std::error_code error;
  const auto file_size = std::filesystem::file_size(file_path, error);
  if (error)
    fail("Unable to get the TrueType font size");

  if (file_size == 0 ||
      file_size > std::numeric_limits<std::size_t>::max())
    fail("Invalid TrueType font size");

  const std::size_t size = static_cast<std::size_t>(file_size);
  if (size < 12)
    fail("TrueType font is too small");

  font_data.resize(size);

  FILE *source = nullptr;
  FILE *fd = PADDLEFISH_FOPEN(source, path.c_str(), "rb");
  if (!fd)
    fail("Unable to open the TrueType font");

  const std::size_t bytes_read =
    std::fread(font_data.data(), 1, size, fd);
  const int close_result = std::fclose(fd);
  if (bytes_read != size || close_result != 0)
    fail("Unable to read the TrueType font");

  impl = std::make_unique<Impl>();

  FontMetadata metadata;
  int font_offset = 0;
  std::string structure_error;
  if (!validate_font(font_data.data(), size, index, font_offset, metadata,
                     structure_error))
    fail("Invalid TrueType font (" + structure_error + ")");

  impl->metadata = metadata;

  if (!stbtt_InitFont(&impl->font_info, font_data.data(), font_offset))
    fail("Error initializing the TrueType font");
#else
  (void)index;
  throw std::runtime_error("TrueType fonts are not supported");
#endif
}

paddlefish::TrueTypeFont::~TrueTypeFont() = default;

std::string paddlefish::TrueTypeFont::get_file_name() const
{
  return file_path.generic_string();
}

const unsigned char* paddlefish::TrueTypeFont::get_font_data() const
{
  return font_data.empty() ? nullptr : font_data.data();
}

std::size_t paddlefish::TrueTypeFont::get_font_size() const
{
  return font_data.size();
}

std::string paddlefish::TrueTypeFont::get_font_name() const
{
PADDLEFISH_ONLY_TRUETYPE(
  const std::string name = font_name_from_table(impl->font_info,
                                                font_data.size());

  if (!name.empty())
    return name;

  const std::string fallback = file_path.stem().string();
  return fallback.empty() ? "TrueTypeFont" : fallback;
)
}

uint16_t paddlefish::TrueTypeFont::get_first_char() const
{
  return 0;
}

uint16_t paddlefish::TrueTypeFont::get_last_char() const
{
  return 255;
}

uint16_t paddlefish::TrueTypeFont::get_glyph_index(uint16_t c) const
{
PADDLEFISH_ONLY_TRUETYPE(
  const int glyph_index = stbtt_FindGlyphIndex(&impl->font_info, c);
  if (glyph_index <= 0 || glyph_index >= impl->font_info.numGlyphs)
    return 0;

  return static_cast<uint16_t>(glyph_index);
)
}

float paddlefish::TrueTypeFont::get_scale() const
{
PADDLEFISH_ONLY_TRUETYPE(
  return stbtt_ScaleForMappingEmToPixels(&impl->font_info, 1000.f);
)
}

void paddlefish::TrueTypeFont::get_bbox(double* font_bbox) const
{
PADDLEFISH_ONLY_TRUETYPE(
  int x0 = 0;
  int y0 = 0;
  int x1 = 0;
  int y1 = 0;

  stbtt_GetFontBoundingBox(&impl->font_info, &x0, &y0, &x1, &y1);

  font_bbox[0] = (double)x0;
  font_bbox[1] = (double)y0;
  font_bbox[2] = (double)x1;
  font_bbox[3] = (double)y1;
)
}

void paddlefish::TrueTypeFont::get_vmetrics(double* ascent,
                                            double* descent,
                                            double* line_gap) const
{
PADDLEFISH_ONLY_TRUETYPE(
  int ascent_int;
  int descent_int;
  int line_gap_int;

  stbtt_GetFontVMetrics(&impl->font_info, &ascent_int, &descent_int, &line_gap_int);

  *ascent = (double)ascent_int;
  *descent = (double)descent_int;
  *line_gap = (double)line_gap_int;
)
}

void paddlefish::TrueTypeFont::get_widths(uint16_t first_char,
                                          uint16_t last_char,
                                          long* widths) const
{
PADDLEFISH_ONLY_TRUETYPE(
  if (last_char < first_char || !widths)
    return;

  const std::size_t offset = first_char;
  for (unsigned int c = first_char; ; ++c)
  {
    const int glyph_index = get_glyph_index(static_cast<uint16_t>(c));

    if (glyph_index == 0)
    {
      widths[c - offset] = 0;
    }
    else
    {
      int advance_width;
      stbtt_GetGlyphHMetrics(&impl->font_info, glyph_index, &advance_width,
                             NULL);
      widths[c - offset] = (long)advance_width;
    }

    if (c == last_char)
      break;
  }
)
}

int paddlefish::TrueTypeFont::get_flags() const
{
PADDLEFISH_ONLY_TRUETYPE(
  int flags = impl->metadata.unicode_cmap ? 32 : 4; // Nonsymbolic / Symbolic
  if (impl->metadata.fixed_pitch)
    flags |= 1;      // FixedPitch
  if (impl->metadata.italic)
    flags |= 64;     // Italic
  if (impl->metadata.bold)
    flags |= 1 << 18; // ForceBold
  return flags;
)
}

double paddlefish::TrueTypeFont::get_italic_angle() const
{
PADDLEFISH_ONLY_TRUETYPE(
  return impl->metadata.italic_angle;
)
}

int paddlefish::TrueTypeFont::get_cap_height() const
{
PADDLEFISH_ONLY_TRUETYPE(
  if (impl->metadata.cap_height > 0)
    return impl->metadata.cap_height;

  auto get_height = [&](uint16_t c, int &height) -> bool
  {
    const int glyph_index = get_glyph_index(c);
    if (glyph_index == 0)
      return false;

    height = 0;
    if (!stbtt_GetGlyphBox(&impl->font_info, glyph_index, NULL, NULL, NULL,
                           &height))
      return false;

    return height > 0;
  };

  int cap_height = 0;
  if (get_height('E', cap_height) || get_height('F', cap_height) ||
      get_height('I', cap_height))
    return cap_height;

  return 0;
)
}

int paddlefish::TrueTypeFont::get_stemv() const
{
PADDLEFISH_ONLY_TRUETYPE(
  // Approximate the stem width from the OS/2 weight class, using the
  // PDFlib-Lite values as references:
  // https://fossies.org/dox/PDFlib-Lite-7.0.5p3/ft__font_8h.html
  const int weight = impl->metadata.weight_class;
  if (weight < 200)
    return 50;   // Minimum
  if (weight < 400)
    return 71;   // Light
  if (weight < 500)
    return 109;  // Normal
  if (weight < 600)
    return 125;  // Medium
  if (weight < 700)
    return 135;  // Semibold
  if (weight < 800)
    return 165;  // Bold
  if (weight < 900)
    return 201;  // Extrabold
  return 241;    // Black
)
}

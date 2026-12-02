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

#include <cstdint>
#include <string>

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

} // namespace
#endif

paddlefish::TrueTypeFont::TrueTypeFont(std::filesystem::path& file, int index) :
file_path(file)
{
PADDLEFISH_ONLY_TRUETYPE(
  auto file_size = std::filesystem::file_size(file);
  font_data =
    (const unsigned char*)malloc(file_size * sizeof(const unsigned char));

  FILE *source;
  auto fd = PADDLEFISH_FOPEN(source, file.generic_string().c_str(), "rb");
  fread((void*)font_data, 1, file_size, source);
  fclose(fd);

  if (!stbtt_InitFont(&font_info,
                      font_data,
                      stbtt_GetFontOffsetForIndex(font_data, index)))
    throw std::runtime_error("Error initializing TrueType font");
)
}

paddlefish::TrueTypeFont::~TrueTypeFont()
{
  free((void*)font_data);
}

std::string paddlefish::TrueTypeFont::get_file_name() const
{
  return file_path.generic_string();
}

const unsigned char* paddlefish::TrueTypeFont::get_font_data() const
{
  return font_data;
}

std::string paddlefish::TrueTypeFont::get_font_name() const
{
PADDLEFISH_ONLY_TRUETYPE(
  const std::string name =
    font_name_from_table(font_info,
                         static_cast<size_t>(
                           std::filesystem::file_size(file_path)));

  if (!name.empty())
    return name;

  const std::string fallback = file_path.stem().string();
  return fallback.empty() ? "TrueTypeFont" : fallback;
)
}

wchar_t paddlefish::TrueTypeFont::get_first_char() const
{
  return 0;
}

wchar_t paddlefish::TrueTypeFont::get_last_char() const
{
  return 255;
}

uint16_t paddlefish::TrueTypeFont::get_glyph_index(uint16_t c) const
{
PADDLEFISH_ONLY_TRUETYPE(
  return stbtt_FindGlyphIndex(&font_info, c);
)
}

float paddlefish::TrueTypeFont::get_scale() const
{
PADDLEFISH_ONLY_TRUETYPE(
  return stbtt_ScaleForMappingEmToPixels(&font_info, 1000.f);
)
}

void paddlefish::TrueTypeFont::get_bbox(double* font_bbox) const
{
PADDLEFISH_ONLY_TRUETYPE(
  int x0 = 0;
  int y0 = 0;
  int x1 = 0;
  int y1 = 0;

  stbtt_GetFontBoundingBox(&font_info, &x0, &y0, &x1, &y1);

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

  stbtt_GetFontVMetrics(&font_info, &ascent_int, &descent_int, &line_gap_int);

  *ascent = (double)ascent_int;
  *descent = (double)descent_int;
  *line_gap = (double)line_gap_int;
)
}

void paddlefish::TrueTypeFont::get_widths(wchar_t first_char,
                                          wchar_t last_char,
                                          long* widths) const
{
PADDLEFISH_ONLY_TRUETYPE(
  for (wchar_t c = first_char; c <= last_char; ++c)
  {
    const int glyph_index = stbtt_FindGlyphIndex(&font_info, c);

    if (glyph_index == 0)
    {
      widths[c - first_char] = 0;
    }
    else
    {
      int advance_width;
      stbtt_GetGlyphHMetrics(&font_info, glyph_index, &advance_width, NULL);
      widths[c - first_char] = (long)advance_width;
    }
  }
)
}

int paddlefish::TrueTypeFont::get_flags() const
{
  return 4; // TODO
}

int paddlefish::TrueTypeFont::get_italic_angle() const
{
  return -12; // TODO
}

int paddlefish::TrueTypeFont::get_cap_height() const
{
PADDLEFISH_ONLY_TRUETYPE(
  int cap_e_height;
  int ret;

  ret =
    stbtt_GetCodepointBox(&font_info, 'E', NULL, NULL, NULL, &cap_e_height) ||
    stbtt_GetCodepointBox(&font_info, 'F', NULL, NULL, NULL, &cap_e_height) ||
    stbtt_GetCodepointBox(&font_info, 'I', NULL, NULL, NULL, &cap_e_height);

  if (ret)
    return cap_e_height;

  return 0;
)
}

int paddlefish::TrueTypeFont::get_stemv() const
{
  /* We need some heuristic for the StemV. We can use PDFlib-lite values, see
  https://fossies.org/dox/PDFlib-Lite-7.0.5p3/ft__font_8h.html for reference:
     FNT_STEMV_MIN   50
     FNT_STEMV_LIGHT   71
     FNT_STEMV_NORMAL   109
     FNT_STEMV_MEDIUM   125
     FNT_STEMV_SEMIBOLD   135
     FNT_STEMV_BOLD   165
     FNT_STEMV_EXTRABOLD   201
     FNT_STEMV_BLACK   241 */
  return 109; // TODO: get the heuristic based on the font name.
}

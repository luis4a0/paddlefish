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

#ifndef PADDLEFISH_TRUETYPE_H
#define PADDLEFISH_TRUETYPE_H

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>

#ifdef PADDLEFISH_USE_STB_TRUETYPE
#include <stb_truetype.h>
#define PADDLEFISH_ONLY_TRUETYPE(code) code
#else
typedef void* stbtt_fontinfo;
#define PADDLEFISH_ONLY_TRUETYPE(code) \
throw std::runtime_error("TrueType fonts are not supported");
#endif

#ifdef PADDLEFISH_WINDOWS
#define PADDLEFISH_FOPEN(source, file, mode) \
    (fopen_s(&(source), (file), (mode)) == 0 ? (source) : nullptr)
#else
#define PADDLEFISH_FOPEN(source, file, mode) \
    ((source) = fopen((file), (mode)))
#endif

namespace paddlefish {

class TrueTypeFont;
typedef typename std::shared_ptr<TrueTypeFont> TrueTypeFontPtr;

class TrueTypeFont
{
  public:
  TrueTypeFont(std::filesystem::path file, int index = 0);
  ~TrueTypeFont();

  TrueTypeFont(const TrueTypeFont&) = delete;
  TrueTypeFont& operator=(const TrueTypeFont&) = delete;
  TrueTypeFont(TrueTypeFont&&) = delete;
  TrueTypeFont& operator=(TrueTypeFont&&) = delete;

  std::string get_file_name() const;
  const unsigned char*  get_font_data() const;
  std::size_t get_font_size() const;
  std::string get_font_name() const;

  // PDF character codes covered by the generated font dictionaries. Paddlefish
  // writes one-byte codes for simple fonts and two-byte Identity-H codes whose
  // low byte is the character code for CID fonts, so both use 0..255.
  wchar_t get_first_char() const;
  wchar_t get_last_char() const;
  uint16_t get_glyph_index(uint16_t c) const;
  float get_scale() const;
  void get_bbox(double* font_bbox) const;
  void get_vmetrics(double* ascent, double* descent, double* line_gap) const;

  // Fill widths for the character-code range [first_char, last_char] with raw
  // font units. The caller scales them to PDF's 1000-unit text space.
  void get_widths(wchar_t first_char, wchar_t last_char, long* widths) const;
  int get_flags() const;
  int get_italic_angle() const;
  int get_cap_height() const;
  int get_stemv() const;

  private:
  std::filesystem::path file_path;
  const unsigned char* font_data = nullptr;
  std::size_t font_data_size = 0;
  [[ maybe_unused ]] stbtt_fontinfo font_info{};
};
} // namespace paddlefish

#endif // PADDLEFISH_TRUETYPE_H

// vim: ts=2:sw=2:expandtab

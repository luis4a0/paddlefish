// Copyright (c) 2022-2023 Luis Peñaranda. All rights reserved.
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

#ifndef PADDLEFISH_TRUETYPE_H
#define PADDLEFISH_TRUETYPE_H

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef PADDLEFISH_USE_STB_TRUETYPE
#define PADDLEFISH_ONLY_TRUETYPE(code) code
#else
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

// Loads and validates a TrueType font so that it can be embedded in a PDF.
//
// The constructor checks the sfnt structure before initializing STB. That
// preflight is a best-effort validation, not a security boundary: do not load
// untrusted fonts (see README.md).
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
  uint16_t get_first_char() const;
  uint16_t get_last_char() const;

  // Return the glyph index for Unicode code point c, or 0 when c is unmapped.
  // Glyph index 0 is also the .notdef glyph, so callers cannot distinguish an
  // unmapped code point from an explicit .notdef mapping.
  uint16_t get_glyph_index(uint16_t c) const;
  float get_scale() const;
  void get_bbox(double* font_bbox) const;
  void get_vmetrics(double* ascent, double* descent, double* line_gap) const;

  // Fill widths for the character-code range [first_char, last_char] with raw
  // font units. The caller scales them to PDF's 1000-unit text space. Code
  // points without a mapped glyph get width 0. An inverted range is ignored.
  void get_widths(uint16_t first_char, uint16_t last_char, long* widths) const;

  // Build a TrueType subset program containing glyph 0 (.notdef) and the glyphs
  // needed to render the given Unicode code points. Composite glyph components
  // are included. The returned bytes are a valid sfnt font with compact glyph
  // IDs and a cmap mapping the requested code points. Throws std::runtime_error
  // on invalid input or unsupported font structure.
  std::string get_subset_program(const std::vector<uint16_t>& code_points) const;
  int get_flags() const;
  double get_italic_angle() const;
  int get_cap_height() const;
  int get_stemv() const;

  private:
  struct Impl;

  std::filesystem::path file_path;
  std::vector<unsigned char> font_data;
  std::unique_ptr<Impl> impl;
};
} // namespace paddlefish

#endif // PADDLEFISH_TRUETYPE_H

// vim: ts=2:sw=2:expandtab

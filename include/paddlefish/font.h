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

#ifndef PADDLEFISH_FONT_H
#define PADDLEFISH_FONT_H

#include "pdf_object.h"
#include "truetype.h"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace paddlefish {

class Font;

typedef std::shared_ptr<Font> FontPtr;

#define NOT_EMBEDDED  0
#define EMBEDDED_FONT 1
#define SUBSET        2

class Font: public PdfObject
{
public:
  enum class Type:std::uint8_t
  {
    STANDARD_TYPE_1,
    TRUE_TYPE,
    CID_TYPE_2
  };
  
  // Constructor for a standard Type 1 font. Only the font name must be given.
  Font(const std::string &name);

  Font(Type font_type, TrueTypeFontPtr font, unsigned embed = EMBEDDED_FONT);

  // Generate a unique six-capitals tag for the font. This is used only
  // when the font is subset.
  const std::string generate_tag();

  // Get a string containing the widths of this font. If the font is
  // TrueType, then use the output as the /Widths array. If it is a
  // Type 2 CID font, then use the output as the /W array.
  std::string get_widths() const;

  // Get a string containing the font descriptor object for this font.
  const std::string get_font_descriptor() const;

  // Get the name of the file containing the font program.
  const std::string get_file_name() const;

  // Get a string containing the font program if possible.
  const std::string get_font_program() const;

  // Record character codes used by this font (for subsetting).
  void mark_used_chars(const std::string &chars);
  bool has_used_chars() const { return !used_chars.empty(); }
  std::vector<uint16_t> get_used_code_points() const;

  // For subset fonts, return the glyph id used in the subset program.
  uint16_t get_subset_glyph_id(uint16_t code_point) const;

  // Rebuild cached subset using currently marked chars.
  void rebuild_subset() const;

  // Set the object number of the widths array.
  void set_widths_ref(unsigned ref) { widths_ref = ref; }
  unsigned get_widths_ref() const { return widths_ref; }

  // Set the object number of the font descriptor.
  void set_font_descriptor_ref(unsigned ref) { font_descriptor_ref = ref; }
  unsigned get_font_descriptor_ref() const { return font_descriptor_ref; }

  // Set the object number containing the stream with the font program.
  void set_font_file_ref(unsigned ref) { font_file_ref = ref; }
  unsigned get_font_file_ref() const { return font_file_ref; }

  // Set the object number of the descendant font.
  void set_descendant_ref(unsigned ref) { descendant_ref = ref; }

  // Set the object number of the CID to GID map.
  void set_map_ref(unsigned ref) { map_ref = ref; }
  unsigned get_map_ref() const { return map_ref; }

  // Get a string containing the font object to write on the PDF. The
  // references to widths and font descriptor must be set.
  const std::string get_contents() const;

  // Write the contents to a stream, same preconditions as get_contents().
  std::ostream& to_stream(std::ostream &o) const { return o << get_contents(); }

  Font::Type get_font_type() const { return type; }

  PdfObject::Type get_type() const { return PdfObject::Type::FONT; }

  unsigned get_embedding() const { return embedding; }

  void set_name(const std::string &new_name) { base_font = new_name; }
  std::string get_name() const;

private:
  Font::Type type = Font::Type::STANDARD_TYPE_1;
  std::string base_font;
  std::string base_font_tag;
  std::array<bool, 256> used_chars{};

  // Cached subset data (built lazily for SUBSET embedding).
  mutable bool subset_built = false;
  mutable std::string subset_program_cache;
  mutable std::vector<uint16_t> subset_code_points;
  mutable std::vector<uint16_t> subset_glyph_ids; // parallel to subset_code_points
  void ensure_subset_built() const;

  TrueTypeFontPtr ttf;

  // Some data needed for the font dictionary.
  uint16_t first_char = 0, last_char = 0;

  [[maybe_unused]] float scale = 0;
  unsigned widths_ref = 0, font_descriptor_ref = 0, font_file_ref = 0,
    descendant_ref = 0, map_ref = 0;
  unsigned embedding = NOT_EMBEDDED;
  [[maybe_unused]] unsigned flags = 0;
  [[maybe_unused]] double ppEm = 0;

  // Some data needed for the font descriptor dictionary.
  [[maybe_unused]] std::array<double, 4> font_bbox{};
  double italic_angle = 0, ascent = 0, descent = 0,
    leading = 0, cap_height = 0, stem_v = 0;
};

} // namespace paddlefish

#endif // PADDLEFISH_FONT_H

// vim: ts=2:sw=2:expandtab

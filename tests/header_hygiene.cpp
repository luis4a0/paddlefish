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

// This target deliberately does not add the STB include directory. The public
// headers must compile using only the installed include directories.
#include <paddlefish/font.h>
#include <paddlefish/truetype.h>

int main()
{
  const paddlefish::TrueTypeFontPtr font;
  const paddlefish::Font standard("Helvetica");

  if (font)
    return 1;

  return standard.get_font_type() == paddlefish::Font::Type::STANDARD_TYPE_1 ?
    0 : 1;
}

// vim: ts=2:sw=2:expandtab

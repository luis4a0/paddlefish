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

#include <paddlefish/truetype.h>

#include <filesystem>
#include <iostream>
#include <string>

int main()
{
  std::filesystem::path font_path(PADDLEFISH_TEST_FONT);
  paddlefish::TrueTypeFont font(font_path);
  const std::string name = font.get_font_name();

  if (name != "OpenSans-Regular")
  {
    std::cerr << "Unexpected font name: " << name << '\n';
    return 1;
  }

  std::cout << name << '\n';
  return 0;
}

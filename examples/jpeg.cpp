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

#include <paddlefish/paddlefish.h>

#include <fstream>
#include <iostream>

int main()
{
  paddlefish::DocumentPtr d(new paddlefish::Document());
  d->get_info().title = "Example of JPEG tools";
  d->get_info().author = "Luis";

  paddlefish::PagePtr p(new paddlefish::Page());
  unsigned id_courier = d->add_standard_type1_font("Courier");

  // STB Image reads intrinsic JPEG dimensions and infers the colorspace.
  p->add_jpeg_image("../resources/orgonite.jpg",
                    INCHES(.5), INCHES(5.5), INCHES(3), INCHES(3),
                    COLORSPACE_AUTO);

  double matrix23[6] = {INCHES(3), 0.0, 0.0, INCHES(3), INCHES(4.0), INCHES(1.0)};
  p->add_jpeg_image("../resources/orgonite_gray.jpg",
                    matrix23,
                    COLORSPACE_AUTO);

  // CMYK JPEG: COLORSPACE_AUTO should infer DeviceCMYK.
  p->add_jpeg_image("../resources/orgonite_cmyk.jpg",
                    INCHES(.5), INCHES(1.0), INCHES(3), INCHES(3),
                    COLORSPACE_AUTO);

  p->add_text(id_courier, 14, INCHES(.5), INCHES(5.1), "RGB JPEG (size/colorspace inferred)");
  p->add_text(id_courier, 14, INCHES(4.0), INCHES(.7), "Gray JPEG (size/colorspace inferred)");
  p->add_text(id_courier, 14, INCHES(.5), INCHES(.7), "CMYK JPEG (size/colorspace inferred)");

  d->push_back_page(p);

  try
  {
    std::ofstream f("jpeg.pdf", std::ios_base::out | std::ios_base::binary);
    d->to_stream(f);
    f.close();
  }
  catch (std::runtime_error &e)
  {
    std::cout << "Error generating PDF: " << e.what() << std::endl;
    return -1;
  }

  return 0;
}

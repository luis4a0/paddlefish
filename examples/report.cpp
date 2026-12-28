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

// This example draws a one-page quarterly operations report: a gradient
// header band, a bar chart, a justified summary paragraph and a footer.
//
// Unlike the invoice and labels examples, everything here is typeset with
// embedded Open Sans subsets (Regular, Bold and Italic). The advance width
// of every string is read from the font programs with
// TrueTypeFont::get_widths(), scaled exactly as Font::get_widths() does for
// the PDF /Widths array, so the word wrap, the justification, the centering
// of the chart labels and the right-aligned captions all use the numbers a
// viewer uses to place the glyphs. No width table is typed by hand.
//
// The header band is an axial shading painted with draw_shading_pattern()
// inside a clipping rectangle: an exponential interpolation function
// (add_interpolation_function) interpolates between the two colors of the
// band, and add_shading() ties it to the axial geometry.
//
// All the data in the report is fictional.

#include <paddlefish/paddlefish.h>

#include <array>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

// ---------------------------------------------------------------------------
// Page geometry (A4, margins in millimeters via the library macros).
// ---------------------------------------------------------------------------
const double PAGE_W = MILIMETERS(210);
const double PAGE_H = MILIMETERS(297);
const double MARGIN = MILIMETERS(18);

const double HEADER_H = MILIMETERS(30);
const double BAND_BOTTOM = PAGE_H - HEADER_H;

// Plot of the bar chart. The left edge leaves room for the scale labels.
const double PLOT_LEFT = MARGIN + MILIMETERS(16);
const double PLOT_RIGHT = PAGE_W - MARGIN;
const double PLOT_TOP = BAND_BOTTOM - MILIMETERS(32);
const double PLOT_BOTTOM = MILIMETERS(72);
const double AXIS_MAX = 200.;  // Top gridline, in thousand EUR.

const double BODY_SIZE = 10.;
const double LINE_STEP = MILIMETERS(5);

// ---------------------------------------------------------------------------
// Colors (DeviceRGB). The first two also define the gradient of the band.
// ---------------------------------------------------------------------------
const double NAVY[3] = {0.07, 0.16, 0.34};
const double TEAL[3] = {0.04, 0.47, 0.45};
const double DARK[3] = {0.15, 0.15, 0.15};
const double GRAY[3] = {0.45, 0.45, 0.45};
const double RULE[3] = {0.80, 0.80, 0.80};
const double WHITE[3] = {1.0, 1.0, 1.0};

// ---------------------------------------------------------------------------
// Chart data (fictional, revenue of the first quarter in thousand EUR).
// ---------------------------------------------------------------------------
const unsigned NUM_REGIONS = 6;
const char *REGIONS[NUM_REGIONS] = {
  "North", "South", "East", "West", "Central", "Online"
};
const double REVENUE[NUM_REGIONS] = {128.4, 96.1, 154.7, 71.3, 112.9, 187.5};

// Fixed-point formatting with the C locale (snprintf never honors the
// global locale, so the PDF stream always gets a dot as decimal separator).
std::string num(double v)
{
  char buf[64];
  snprintf(buf, sizeof(buf), "%.2f", v);
  return std::string(buf);
}

// ---------------------------------------------------------------------------
// Fonts. Every string is measured with the metrics of the font that renders
// it: the advance widths are read from the font program indexed by
// character code, which for ASCII is also the Unicode code point the cmap
// table of the font is queried with, so the table matches what a viewer
// computes for the same string. The scaling and rounding mirror
// Font::get_widths(), which writes the same numbers to the PDF /Widths
// array: the result is in 1/1000 text-space units, multiplied by the font
// size to get user-space width.
// ---------------------------------------------------------------------------
struct TextFont
{
  unsigned id;
  std::array<long, 256> widths;
};

TextFont load_font(const paddlefish::DocumentPtr &d,
                   const std::filesystem::path &font_dir,
                   const char *file_name)
{
  std::filesystem::path path = font_dir / file_name;
  paddlefish::TrueTypeFontPtr ttf(new paddlefish::TrueTypeFont(path));

  TextFont font;
  font.widths.fill(0);
  ttf->get_widths(0, 255, font.widths.data());
  for (long &w : font.widths)
    w = std::lround(static_cast<double>(w) * ttf->get_scale());

  font.id = d->add_truetype_font(ttf, SUBSET);
  return font;
}

double text_width(const TextFont &font, const std::string &s, double size)
{
  double width = 0.;
  for (char ch : s)
    width += font.widths[static_cast<unsigned char>(ch)];
  return width * size / 1000.;
}

// Draw text with its left edge at left_x.
void text_left(const paddlefish::PagePtr &page, const TextFont &font,
               double size, double left_x, double y, const std::string &s)
{
  page->add_text(font.id, size, left_x, y, s);
}

// Draw text with its right edge at right_x.
void text_right(const paddlefish::PagePtr &page, const TextFont &font,
                double size, double right_x, double y, const std::string &s)
{
  page->add_text(font.id, size, right_x - text_width(font, s, size), y, s);
}

// Draw text centered on center_x.
void text_center(const paddlefish::PagePtr &page, const TextFont &font,
                 double size, double center_x, double y, const std::string &s)
{
  page->add_text(font.id, size, center_x - text_width(font, s, size) / 2.,
                 y, s);
}

// Greedy word wrap: pack as many words of the text as fit in max_width.
std::vector<std::string> wrap(const TextFont &font, double size,
                              const std::string &text, double max_width)
{
  std::vector<std::string> lines;
  std::string line;
  std::istringstream words(text);
  std::string word;

  while (words >> word)
  {
    std::string candidate = line.empty() ? word : line + " " + word;
    if (!line.empty() && text_width(font, candidate, size) > max_width)
    {
      lines.push_back(line);
      line = word;
    }
    else
      line = candidate;
  }
  if (!line.empty())
    lines.push_back(line);

  return lines;
}

// Draw one line with both edges on [x, x + width]: the extra space is
// spread between the words, each one drawn at its own measured position.
// The last line of a paragraph is drawn left aligned instead, so this is
// not called for it.
void draw_justified(const paddlefish::PagePtr &page, const TextFont &font,
                    double size, double x, double y, double width,
                    const std::string &line)
{
  std::istringstream words(line);
  std::vector<std::string> tokens;
  std::string word;
  while (words >> word)
    tokens.push_back(word);

  double natural = 0.;
  for (const std::string &w : tokens)
    natural += text_width(font, w, size);

  double gap = tokens.size() > 1 ? (width - natural) / (tokens.size() - 1)
                                 : 0.;

  double cx = x;
  for (const std::string &w : tokens)
  {
    page->add_text(font.id, size, cx, y, w);
    cx += text_width(font, w, size) + gap;
  }
}

// ---------------------------------------------------------------------------
// Drawing helpers. Fill colors go through the color API of the page; line
// attributes (width and stroke color) are emitted as raw operators with the
// path itself, which is what the content stream ends up carrying anyway.
// ---------------------------------------------------------------------------
void fill_rect(const paddlefish::PagePtr &page, double x, double y,
               double w, double h, const double rgb[3])
{
  page->set_color(NONSTROKING, rgb[0], rgb[1], rgb[2]);
  page->add_command(num(x) + " " + num(y) + " " + num(w) + " " + num(h) +
                    " re f\n");
}

void line(const paddlefish::PagePtr &page, double x1, double y1,
          double x2, double y2, double width, const double rgb[3])
{
  std::string cmd = num(width) + " w " + num(rgb[0]) + " " + num(rgb[1]) +
                    " " + num(rgb[2]) + " RG " + num(x1) + " " + num(y1) +
                    " m " + num(x2) + " " + num(y2) + " l S\n";
  page->add_command(cmd);
}

// Section heading with a rule under it. The fill color is set explicitly
// because the graphics state still carries the white of the header band.
void section_title(const paddlefish::PagePtr &page, const TextFont &bold,
                   double y, const std::string &title)
{
  page->set_color(NONSTROKING, NAVY[0], NAVY[1], NAVY[2]);
  text_left(page, bold, 13., MARGIN, y, title);
  line(page, MARGIN, y - 7., PAGE_W - MARGIN, y - 7., 1., NAVY);
}

// ---------------------------------------------------------------------------
// The header band: an axial shading painted inside a clipping rectangle,
// then the white title on top of it.
// ---------------------------------------------------------------------------
void draw_header(const paddlefish::DocumentPtr &d,
                 const paddlefish::PagePtr &page, const TextFont &bold,
                 const TextFont &regular)
{
  // Exponential interpolation function between the two colors of the band.
  double c0[] = {NAVY[0], NAVY[1], NAVY[2]};
  double c1[] = {TEAL[0], TEAL[1], TEAL[2]};
  unsigned function = d->add_interpolation_function(3, c0, c1, 1.0);

  // Axial shading along the horizontal midline of the band, extended past
  // both ends of the axis so the band shows the full range of colors.
  double axis_y = BAND_BOTTOM + HEADER_H / 2.;
  double coords[] = {0., axis_y, PAGE_W, axis_y};
  unsigned shading = d->add_shading(2, COLORSPACE_DEVICERGB, coords, 0., 1.,
                                    function, true, true);

  page->add_command("q 0 " + num(BAND_BOTTOM) + " " + num(PAGE_W) + " " +
                    num(HEADER_H) + " re W n\n");
  page->draw_shading_pattern(shading);
  page->add_command("Q\n");

  page->set_color(NONSTROKING, WHITE[0], WHITE[1], WHITE[2]);
  text_left(page, bold, 21., MARGIN, PAGE_H - MILIMETERS(15),
            "Quarterly Operations Report");
  text_left(page, regular, 10., MARGIN, BAND_BOTTOM + MILIMETERS(9),
            "Q1 2026 - fictional figures");
  text_right(page, regular, 10., PAGE_W - MARGIN, BAND_BOTTOM + MILIMETERS(9),
             "Report 01/2026");
}

// ---------------------------------------------------------------------------
// The bar chart: gridlines with the scale on the left, one bar per region,
// the value above each bar and the region below it, both centered on the
// bar with the measured width of the label.
// ---------------------------------------------------------------------------
void draw_chart(const paddlefish::PagePtr &page, const TextFont &regular,
                const TextFont &bold)
{
  // Gridlines every 50 units, with the scale to the left of the plot.
  page->set_color(NONSTROKING, GRAY[0], GRAY[1], GRAY[2]);
  for (unsigned tick = 0; tick <= 4; ++tick)
  {
    double y = PLOT_BOTTOM + (PLOT_TOP - PLOT_BOTTOM) * tick / 4.;
    if (tick > 0)
      line(page, PLOT_LEFT, y, PLOT_RIGHT, y, 0.5, RULE);

    char label[16];
    snprintf(label, sizeof(label), "%g", AXIS_MAX * tick / 4.);
    text_right(page, regular, 8., PLOT_LEFT - MILIMETERS(2), y - 2.5, label);
  }

  line(page, PLOT_LEFT, PLOT_BOTTOM, PLOT_RIGHT, PLOT_BOTTOM, 0.8, GRAY);

  // The best region of the quarter gets the accent color.
  unsigned top = 0;
  for (unsigned i = 1; i < NUM_REGIONS; ++i)
    if (REVENUE[i] > REVENUE[top])
      top = i;

  double slot = (PLOT_RIGHT - PLOT_LEFT) / NUM_REGIONS;
  double bar_w = slot * 0.5;

  for (unsigned i = 0; i < NUM_REGIONS; ++i)
  {
    double h = REVENUE[i] / AXIS_MAX * (PLOT_TOP - PLOT_BOTTOM);
    double x = PLOT_LEFT + slot * i + (slot - bar_w) / 2.;
    fill_rect(page, x, PLOT_BOTTOM, bar_w, h, i == top ? TEAL : NAVY);

    char value[16];
    snprintf(value, sizeof(value), "%.1f", REVENUE[i]);
    // The value label keeps the color that fill_rect() just set for its
    // bar; the category below the baseline is neutral.
    text_center(page, bold, 8.5, x + bar_w / 2., PLOT_BOTTOM + h + 4., value);

    page->set_color(NONSTROKING, DARK[0], DARK[1], DARK[2]);
    text_center(page, regular, 9., x + bar_w / 2.,
                PLOT_BOTTOM - MILIMETERS(5), REGIONS[i]);
  }
}

// ---------------------------------------------------------------------------
// The summary paragraph, wrapped with the metrics of the font and justified
// word by word, except for the last line.
// ---------------------------------------------------------------------------
void draw_summary(const paddlefish::PagePtr &page, const TextFont &regular,
                  double y)
{
  page->set_color(NONSTROKING, DARK[0], DARK[1], DARK[2]);

  const std::string text =
    "This report summarizes the operations of the fictional company "
    "during the first quarter of 2026. Revenue grew in every region "
    "except West, where a planned warehouse relocation temporarily "
    "reduced capacity. The Online channel kept its leading position "
    "and now accounts for more than a fifth of the total, while "
    "Central recovered the ground lost in the previous quarter. All "
    "figures in this document are invented for the sake of the example.";

  double max_width = PAGE_W - 2. * MARGIN;
  std::vector<std::string> lines = wrap(regular, BODY_SIZE, text, max_width);

  for (size_t i = 0; i < lines.size(); ++i)
  {
    if (i + 1 < lines.size())
      draw_justified(page, regular, BODY_SIZE, MARGIN, y, max_width, lines[i]);
    else
      text_left(page, regular, BODY_SIZE, MARGIN, y, lines[i]);
    y -= LINE_STEP;
  }
}

void draw_footer(const paddlefish::PagePtr &page, const TextFont &regular,
                 const TextFont &italic)
{
  line(page, MARGIN, MILIMETERS(16), PAGE_W - MARGIN, MILIMETERS(16), 0.6,
       RULE);
  page->set_color(NONSTROKING, GRAY[0], GRAY[1], GRAY[2]);
  text_left(page, regular, 8., MARGIN, MILIMETERS(11), "Page 1 of 1");
  text_right(page, italic, 8., PAGE_W - MARGIN, MILIMETERS(11),
             "All figures are fictional.");
}

}  // namespace

int main(int, char **argv)
{
  paddlefish::DocumentPtr d(new paddlefish::Document());

  paddlefish::Info &info = d->get_info();
  info.title = "Report example";
  info.author = "Luis";

  // The fonts are copied next to the example by CMake, both in the build
  // tree and when the example is installed.
  std::filesystem::path font_dir =
    std::filesystem::path(argv[0]).parent_path();
  const char *font_files[] = {"OpenSans-Regular.ttf", "OpenSans-Bold.ttf",
                              "OpenSans-Italic.ttf"};

  for (const char *font_file : font_files)
  {
    if (!std::filesystem::exists(font_dir / font_file))
    {
      std::cerr << "Open Sans font not found: " << font_dir / font_file
                << '\n';
      return 2;
    }
  }

  TextFont regular = load_font(d, font_dir, font_files[0]);
  TextFont bold = load_font(d, font_dir, font_files[1]);
  TextFont italic = load_font(d, font_dir, font_files[2]);

  paddlefish::PagePtr page(new paddlefish::Page());
  page->set_mediabox(0, 0, PAGE_W, PAGE_H);

  // Both color spaces used on the page: non-stroking for the fills and the
  // text below, stroking for the rules (whose RGB components are set inline).
  page->set_colorspace(NONSTROKING, COLORSPACE_DEVICERGB);
  page->set_colorspace(STROKING, COLORSPACE_DEVICERGB);

  draw_header(d, page, bold, regular);

  section_title(page, bold, BAND_BOTTOM - MILIMETERS(14),
                "Revenue by region (thousand EUR)");
  draw_chart(page, regular, bold);

  double summary_y = PLOT_BOTTOM - MILIMETERS(16);
  section_title(page, bold, summary_y, "Summary");
  draw_summary(page, regular, summary_y - MILIMETERS(7));

  draw_footer(page, regular, italic);

  d->push_back_page(page);

  try
  {
    std::ofstream f("report.pdf",
                    std::ios_base::out | std::ios_base::binary);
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

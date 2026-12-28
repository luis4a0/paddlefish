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

// This example draws a sheet of shipping labels: 20 fictional orders laid
// out as eight labels per A4 page (three pages), the kind of batch output a
// small e-commerce application produces. Each label carries the recipient,
// the order reference, the weight and a Code 128 (set B) barcode encoding
// the order reference, drawn with raw rectangle operators.
//
// Everything is drawn with the standard-14 Helvetica fonts, so the example
// builds in every configuration (no STB required). Text alignment reuses
// the Adobe core-14 widths in the tables below, cross-checked against
// Ghostscript's metric-compatible Nimbus Sans.
//
// The Code 128 symbol table (107 entries of six module widths) was
// cross-checked between two independent sources: the Wikipedia "Code 128"
// specification table and the python-barcode package
// (barcode/charsets/code128.py). The invariant of every symbol (11 modules,
// even bar total, odd space total) and the Wikipedia worked checksum
// example (Start A + "PJJ123C" -> 54) were verified against both.
//
// All the data in the generated labels is fictional.

#include <paddlefish/paddlefish.h>

#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {

// ---------------------------------------------------------------------------
// Page geometry (A4, margins in millimeters via the library macros).
// ---------------------------------------------------------------------------
const double PAGE_W = MILIMETERS(210);
const double PAGE_H = MILIMETERS(297);
const double MARGIN_X = MILIMETERS(9);
const double MARGIN_TOP = MILIMETERS(9);
const double MARGIN_BOTTOM = MILIMETERS(14);  // room for the page footer.
const double GAP = MILIMETERS(4);             // between labels (die cut).

const unsigned COLS = 2;
const unsigned ROWS = 4;
const unsigned PER_PAGE = COLS * ROWS;
const unsigned NUM_ORDERS = 20;
const unsigned NUM_PAGES = (NUM_ORDERS + PER_PAGE - 1) / PER_PAGE;

const double LABEL_W = (PAGE_W - 2. * MARGIN_X - (COLS - 1) * GAP) / COLS;
const double LABEL_H = (PAGE_H - MARGIN_TOP - MARGIN_BOTTOM -
                        (ROWS - 1) * GAP) / ROWS;
const double PAD = MILIMETERS(3);  // inner padding of every label.

// Barcode block inside a label (y offsets from the label top edge).
const double BARCODE_TOP = 88.;
const double BARCODE_H = 34.;

// ---------------------------------------------------------------------------
// Colors (DeviceRGB).
// ---------------------------------------------------------------------------
const double NAVY[3] = {0.11, 0.20, 0.33};
const double DARK[3] = {0.15, 0.15, 0.15};
const double GRAY[3] = {0.45, 0.45, 0.45};
const double RULE[3] = {0.80, 0.80, 0.80};
const double WHITE[3] = {1.0, 1.0, 1.0};
const double BLACK[3] = {0.0, 0.0, 0.0};

// ---------------------------------------------------------------------------
// Advance widths in glyph units of 1000 for ASCII 32..126, from the Adobe
// core-14 AFM data for Helvetica and Helvetica-Bold (cross-checked against
// Ghostscript's metric-compatible Nimbus Sans). Indexed by char - 32; any
// character outside the range falls back to the space width, which keeps
// text_width() total for the strings this example measures.
// ---------------------------------------------------------------------------
const short WIDTHS_HELVETICA[95] = {
   278,  278,  355,  556,  556,  889,  667,  222,  333,  333,
   389,  584,  278,  333,  278,  278,  556,  556,  556,  556,
   556,  556,  556,  556,  556,  556,  278,  278,  584,  584,
   584,  556, 1015,  667,  667,  722,  722,  667,  611,  778,
   722,  278,  500,  667,  556,  833,  722,  778,  667,  778,
   722,  667,  611,  722,  667,  944,  667,  667,  611,  278,
   278,  278,  469,  556,  222,  556,  556,  500,  556,  556,
   278,  556,  556,  222,  222,  500,  222,  833,  556,  556,
   556,  556,  333,  500,  278,  556,  500,  722,  500,  500,
   500,  334,  260,  334,  584,
};

const short WIDTHS_HELVETICA_BOLD[95] = {
   278,  333,  474,  556,  556,  889,  722,  278,  333,  333,
   389,  584,  278,  333,  278,  278,  556,  556,  556,  556,
   556,  556,  556,  556,  556,  556,  333,  333,  584,  584,
   584,  611,  975,  722,  722,  722,  722,  667,  611,  778,
   722,  278,  556,  722,  611,  833,  722,  778,  667,  778,
   722,  667,  611,  722,  667,  944,  667,  667,  611,  333,
   278,  333,  584,  556,  278,  556,  611,  556,  611,  556,
   333,  611,  611,  278,  278,  556,  278,  889,  611,  611,
   611,  611,  389,  556,  333,  611,  556,  778,  556,  556,
   500,  389,  280,  389,  584,
};

// A standard-14 font together with its width table.
struct TextFont
{
  unsigned id;
  const short *widths;
};

double text_width(const TextFont &font, const std::string &s, double size)
{
  double width = 0.;
  for (char ch : s)
  {
    unsigned char c = static_cast<unsigned char>(ch);
    width += (c >= 32 && c <= 126) ? font.widths[c - 32] : font.widths[0];
  }
  return width * size / 1000.;
}

// Draw text with its right edge at right_x.
void text_right(const paddlefish::PagePtr &page, const TextFont &font,
                double size, double right_x, double y, const std::string &s)
{
  page->add_text(font.id, size, right_x - text_width(font, s, size), y, s);
}

// Draw text with its left edge at left_x (text_width() not needed).
void text_left(const paddlefish::PagePtr &page, const TextFont &font,
               double size, double left_x, double y, const std::string &s)
{
  page->add_text(font.id, size, left_x, y, s);
}

// Fixed-point formatting with the C locale (snprintf never honors the
// global locale, so the PDF stream always gets a dot as decimal separator).
std::string num(double v)
{
  char buf[64];
  snprintf(buf, sizeof(buf), "%.2f", v);
  return std::string(buf);
}

// ---------------------------------------------------------------------------
// Order data (fictional).
// ---------------------------------------------------------------------------
struct Order
{
  const char *name;
  const char *street;
  const char *city;
  const char *ref;     // also encoded in the barcode (13 characters).
  const char *weight;
};

const Order ORDERS[NUM_ORDERS] = {
  {"Ana Garcia", "Calle Mayor 12, 3 B", "28013 Madrid, Spain",
   "ORD-2026-0001", "2,50 kg"},
  {"Klaus Weber", "Hauptstrasse 15", "10115 Berlin, Germany",
   "ORD-2026-0002", "0,80 kg"},
  {"Maria Silva", "Rua das Flores 27", "1200-192 Lisboa, Portugal",
   "ORD-2026-0003", "5,20 kg"},
  {"Jean Laurent", "14 Rue de la Paix", "75002 Paris, France",
   "ORD-2026-0004", "1,15 kg"},
  {"Sofia Rossi", "Via Roma 8", "20121 Milano, Italy",
   "ORD-2026-0005", "12,40 kg"},
  {"Pieter Vries", "Keizersgracht 42", "1015 CE Amsterdam, Netherlands",
   "ORD-2026-0006", "3,00 kg"},
  {"Erik Lindqvist", "Storgatan 3", "114 44 Stockholm, Sweden",
   "ORD-2026-0007", "7,60 kg"},
  {"Katarina Novak", "Wenceslas Square 12", "110 00 Praha, Czechia",
   "ORD-2026-0008", "2,90 kg"},
  {"Lukas Meier", "Bahnhofstrasse 5", "8001 Zurich, Switzerland",
   "ORD-2026-0009", "0,45 kg"},
  {"Elena Popescu", "Strada Unirii 10", "030167 Bucuresti, Romania",
   "ORD-2026-0010", "4,10 kg"},
  {"Marek Kowalski", "Ulica Dluga 3", "00-238 Warszawa, Poland",
   "ORD-2026-0011", "6,75 kg"},
  {"Ingrid Hansen", "Strandvejen 21", "2900 Hellerup, Denmark",
   "ORD-2026-0012", "1,80 kg"},
  {"Patrick Murphy", "17 O'Connell Street", "Dublin 1, Ireland",
   "ORD-2026-0013", "9,30 kg"},
  {"Eleni Papadopoulou", "Odos Akadimias 45", "106 72 Athens, Greece",
   "ORD-2026-0014", "2,25 kg"},
  {"Jan Bakker", "Prinsengracht 100", "1015 JL Amsterdam, Netherlands",
   "ORD-2026-0015", "3,60 kg"},
  {"Laura Virtanen", "Mannerheimintie 12", "00100 Helsinki, Finland",
   "ORD-2026-0016", "5,55 kg"},
  {"Tomasz Zielinski", "Rynek Glowny 7", "31-006 Krakow, Poland",
   "ORD-2026-0017", "0,95 kg"},
  {"Isabelle Moreau", "8 Avenue des Champs", "75008 Paris, France",
   "ORD-2026-0018", "14,20 kg"},
  {"Pedro Navarro", "Calle Serrano 45", "28006 Madrid, Spain",
   "ORD-2026-0019", "3,35 kg"},
  {"Anna Keller", "Marktgasse 9", "4051 Basel, Switzerland",
   "ORD-2026-0020", "6,05 kg"},
};

// ---------------------------------------------------------------------------
// Code 128 symbol table: the six module widths of each of the 107 symbols,
// indexed by symbol value (0..106); value 106 is the stop symbol. Verified
// against two independent sources, see the comment at the top of this file.
// Each symbol is 11 modules: three bars (even total) and three spaces (odd
// total), alternating starting with a bar.
// ---------------------------------------------------------------------------
const char *CODE128_WIDTHS[107] = {
  "212222", "222122", "222221", "121223", "121322", "131222",
  "122213", "122312", "132212", "221213", "221312", "231212",
  "112232", "122132", "122231", "113222", "123122", "123221",
  "223211", "221132", "221231", "213212", "223112", "312131",
  "311222", "321122", "321221", "312212", "322112", "322211",
  "212123", "212321", "232121", "111323", "131123", "131321",
  "112313", "132113", "132311", "211313", "231113", "231311",
  "112133", "112331", "132131", "113123", "113321", "133121",
  "313121", "211331", "231131", "213113", "213311", "213131",
  "311123", "311321", "331121", "312113", "312311", "332111",
  "314111", "221411", "431111", "111224", "111422", "121124",
  "121421", "141122", "141221", "112214", "112412", "122114",
  "122411", "142112", "142211", "241211", "221114", "413111",
  "241112", "134111", "111242", "121142", "121241", "114212",
  "124112", "124211", "411212", "421112", "421211", "212141",
  "214121", "412121", "111143", "111341", "131141", "114113",
  "114311", "411113", "411311", "113141", "114131", "311141",
  "411131", "211412", "211214", "211232", "233111",
};

// Encode text as Code 128 set B: Start B, one symbol per character
// (value = ASCII - 32), then the modulo-103 check symbol. The stop symbol
// is appended by draw_barcode(). The check symbol weights each data symbol
// by its position (1-based) and adds the start symbol value once, matching
// the worked example of the ISO 15417 description: Start A (103) +
// "PJJ123C" gives (103 + 875) mod 103 = 54.
std::vector<int> code128_symbols(const std::string &s)
{
  std::vector<int> symbols;
  symbols.push_back(104);  // Start Code B.
  for (char c : s)
    symbols.push_back(static_cast<unsigned char>(c) - 32);

  int sum = symbols[0];
  for (size_t k = 1; k < symbols.size(); ++k)
    sum += static_cast<int>(k) * symbols[k];
  symbols.push_back(sum % 103);

  return symbols;
}

// Draw a Code 128 barcode as a sequence of filled rectangles: every bar of
// every symbol, then the stop symbol (11 modules) and its final 2-module
// bar. All the rectangle operators of one barcode are accumulated in a
// single path and filled at once with one "f".
void draw_barcode(const paddlefish::PagePtr &page, double x, double y,
                  double w, double h, const std::vector<int> &symbols)
{
  // The standard mandates a quiet zone of 10 modules on both sides.
  const double quiet = 10.;
  double module = w / (11. * symbols.size() + 13. + 2. * quiet);
  double bx = x + quiet * module;
  std::string path;

  // Emit the bars (even runs) of a symbol given as run widths; spaces
  // (odd runs) only advance the cursor.
  auto emit_bars = [&](const char *widths, unsigned runs) {
    for (unsigned r = 0; r < runs; ++r)
    {
      double bw = static_cast<double>(widths[r] - '0') * module;
      if (r % 2 == 0)
        path += num(bx) + " " + num(y) + " " + num(bw) + " " + num(h) +
                " re\n";
      bx += bw;
    }
  };

  for (int symbol : symbols)
    emit_bars(CODE128_WIDTHS[symbol], 6);
  emit_bars(CODE128_WIDTHS[106], 6);              // stop symbol, 11 modules.
  path += num(bx) + " " + num(y) + " " + num(2. * module) + " " +
          num(h) + " re\n";                       // final bar of the stop.

  page->set_color(NONSTROKING, BLACK[0], BLACK[1], BLACK[2]);
  page->add_command(path);
  page->add_command("f\n");
}

// ---------------------------------------------------------------------------
// Drawing helpers. Fill colors go through the color API of the page; line
// attributes (width, dash pattern and stroke color) are emitted as raw
// operators with the path itself, which is what the content stream ends up
// carrying anyway.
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

// Dashed separator inside a label: the dash pattern is set, the line is
// stroked and the pattern is reset, so later lines are solid again. Each
// operator goes on its own line, like the rest of the content stream.
void dashed_line(const paddlefish::PagePtr &page, double x1, double y,
                 double x2)
{
  std::string cmd = "0.5 w " + num(RULE[0]) + " " + num(RULE[1]) + " " +
                    num(RULE[2]) + " RG\n3 2 d\n" + num(x1) + " " + num(y) +
                    " m " + num(x2) + " " + num(y) + " l S\n[] 0 d\n";
  page->add_command(cmd);
}

void set_fill(const paddlefish::PagePtr &page, const double rgb[3])
{
  page->set_color(NONSTROKING, rgb[0], rgb[1], rgb[2]);
}

// ---------------------------------------------------------------------------
// One label, with its top-left corner at (lx, lt).
// ---------------------------------------------------------------------------
void draw_label(const paddlefish::PagePtr &page, const Order &order,
                double lx, double lt, const TextFont &helv,
                const TextFont &helv_bold)
{
  double ix = lx + PAD;               // inner left.
  double ir = lx + LABEL_W - PAD;     // inner right.

  // Header strip.
  fill_rect(page, lx, lt - 14, LABEL_W, 14, NAVY);
  set_fill(page, WHITE);
  text_left(page, helv_bold, 8, ix, lt - 10, "PADDLEFISH LOGISTICS");
  text_right(page, helv_bold, 8, ir, lt - 10, "STANDARD");

  // Recipient block.
  set_fill(page, GRAY);
  text_left(page, helv_bold, 7.5, ix, lt - 28, "SHIP TO");
  text_right(page, helv_bold, 7.5, ir, lt - 28, "ORDER NO.");
  set_fill(page, DARK);
  text_left(page, helv_bold, 11, ix, lt - 44, order.name);
  set_fill(page, NAVY);
  text_right(page, helv_bold, 9.5, ir, lt - 44, order.ref);
  set_fill(page, DARK);
  text_left(page, helv, 9, ix, lt - 59, order.street);
  text_left(page, helv, 9, ix, lt - 73, order.city);
  set_fill(page, DARK);
  text_right(page, helv_bold, 9, ir, lt - 73, order.weight);

  // Dashed separator above the barcode.
  dashed_line(page, ix, lt - 81, ir);

  // Barcode encoding the order reference, and the reference repeated in
  // human-readable form, centered under the bars.
  draw_barcode(page, ix, lt - BARCODE_TOP - BARCODE_H, ir - ix, BARCODE_H,
               code128_symbols(order.ref));
  set_fill(page, DARK);
  double ref_w = text_width(helv, order.ref, 8.5);
  text_left(page, helv, 8.5, ix + (ir - ix - ref_w) / 2., lt - 133,
            order.ref);

  // Fine print at the bottom of the label.
  set_fill(page, GRAY);
  text_left(page, helv, 7, ix, lt - LABEL_H + 9,
            "Delivered to the address above - fictional data");

  // Die-cut border of the label.
  page->add_command("0.5 w " + num(RULE[0]) + " " + num(RULE[1]) + " " +
                    num(RULE[2]) + " RG " + num(lx) + " " +
                    num(lt - LABEL_H) + " " + num(LABEL_W) + " " +
                    num(LABEL_H) + " re S\n");
}

// ---------------------------------------------------------------------------
// One sheet: as many labels as there are orders left, plus the footer.
// ---------------------------------------------------------------------------
void draw_sheet(const paddlefish::PagePtr &page, unsigned page_no,
                const TextFont &helv, const TextFont &helv_bold)
{
  page->set_mediabox(0, 0, PAGE_W, PAGE_H);

  page->set_colorspace(NONSTROKING, COLORSPACE_DEVICERGB);
  page->set_colorspace(STROKING, COLORSPACE_DEVICERGB);

  for (unsigned slot = 0; slot < PER_PAGE; ++slot)
  {
    unsigned i = (page_no - 1) * PER_PAGE + slot;
    if (i >= NUM_ORDERS)
      break;
    unsigned col = slot % COLS;
    unsigned row = slot / COLS;
    double lx = MARGIN_X + col * (LABEL_W + GAP);
    double lt = PAGE_H - MARGIN_TOP - row * (LABEL_H + GAP);
    draw_label(page, ORDERS[i], lx, lt, helv, helv_bold);
  }

  // Page footer.
  line(page, MARGIN_X, 26, PAGE_W - MARGIN_X, 26, 0.5, RULE);
  set_fill(page, GRAY);
  text_left(page, helv, 7.5, MARGIN_X, 14,
            "Paddlefish shipping-label example - fictional data");
  char footer[32];
  snprintf(footer, sizeof(footer), "PAGE %u / %u", page_no, NUM_PAGES);
  text_right(page, helv, 7.5, PAGE_W - MARGIN_X, 14, footer);
}

} // namespace

int main()
{
  paddlefish::DocumentPtr d(new paddlefish::Document());

  paddlefish::Info &info = d->get_info();
  info.title = "Shipping labels example";
  info.author = "Luis";

  // Standard-14 fonts: available in every viewer, no embedding, and no
  // STB dependency, so this example builds in all configurations.
  TextFont helv = {d->add_standard_type1_font("Helvetica"),
                   WIDTHS_HELVETICA};
  TextFont helv_bold = {d->add_standard_type1_font("Helvetica-Bold"),
                        WIDTHS_HELVETICA_BOLD};

  for (unsigned page_no = 1; page_no <= NUM_PAGES; ++page_no)
  {
    paddlefish::PagePtr page(new paddlefish::Page());
    draw_sheet(page, page_no, helv, helv_bold);
    d->push_back_page(page);
  }

  try
  {
    std::ofstream f("labels.pdf",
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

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

// This example draws a complete two-page A4 invoice: header band, buyer
// and metadata blocks, a line-items table with zebra striping, a totals
// block with VAT broken down by rate, payment details and a footer.
// The second page is a copy of the first one, marked with a translucent
// "COPY" watermark, so the example also shows how the same content,
// fonts and graphics state are shared between pages.
//
// Everything is drawn with the standard-14 Helvetica fonts, so the
// example builds in every configuration (no STB required). Numeric
// columns are right-aligned using the Adobe core-14 widths, measured by
// the text_width() helper below.
//
// All the data in the generated invoice is fictional.

#include <paddlefish/paddlefish.h>

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace {

// ---------------------------------------------------------------------------
// Page geometry (A4, margins in millimeters via the library macros).
// ---------------------------------------------------------------------------
const double PAGE_W = MILIMETERS(210);
const double PAGE_H = MILIMETERS(297);
const double MARGIN = MILIMETERS(15);
const double RIGHT = PAGE_W - MARGIN;

// Header band.
const double BAND_TOP = PAGE_H - MARGIN;
const double BAND_H = 66.0;
const double BAND_BOTTOM = BAND_TOP - BAND_H;

// Line-items table.
const double TABLE_TOP = 620.0;
const double HEADER_H = 20.0;
const double ROW_H = 34.0;
const unsigned NUM_ITEMS = 6;
const double TABLE_BOTTOM = TABLE_TOP - HEADER_H - NUM_ITEMS * ROW_H;

const double COL_IDX = MARGIN + 6;      // "#" column, left aligned.
const double COL_DESC = MARGIN + 24;    // description, left aligned.
const double COL_QTY = MARGIN + 250;    // quantities, right aligned.
const double COL_UNIT = MARGIN + 345;   // unit price, right aligned.
const double COL_VAT = MARGIN + 405;    // VAT rate, right aligned.
// COL_AMOUNT is RIGHT.

// Totals block, right aligned.
const double TOTALS_LABEL_RIGHT = RIGHT - 100;
const double TOTALS_ROW1 = TABLE_BOTTOM - 20;
const double TOTALS_SEP = TOTALS_ROW1 - 40;
const double TOTAL_BOX_H = 26.0;
const double TOTAL_BOX_BOTTOM = TOTALS_SEP - 34;

// ---------------------------------------------------------------------------
// Colors (DeviceRGB).
// ---------------------------------------------------------------------------
const double NAVY[3] = {0.11, 0.20, 0.33};
const double ACCENT[3] = {0.16, 0.42, 0.65};
const double ACCENT_TEXT[3] = {0.10, 0.30, 0.55};
const double ZEBRA[3] = {0.955, 0.965, 0.975};
const double TOTAL_BOX[3] = {0.93, 0.95, 0.98};
const double DARK[3] = {0.15, 0.15, 0.15};
const double GRAY[3] = {0.45, 0.45, 0.45};
const double LIGHT[3] = {0.87, 0.90, 0.94};
const double RULE[3] = {0.80, 0.80, 0.80};
const double WHITE[3] = {1.0, 1.0, 1.0};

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

// European money formatting: 10054.0 -> "10.054,00".
std::string money(double v)
{
  long long cents = std::llround(v * 100.);
  long long whole = cents / 100;
  int frac = static_cast<int>(cents % 100);
  std::string digits = std::to_string(whole < 0 ? -whole : whole);
  std::string grouped;
  for (size_t i = 0; i < digits.size(); ++i)
  {
    if (i > 0 && (digits.size() - i) % 3 == 0)
      grouped += '.';
    grouped += digits[i];
  }
  char tail[8];
  snprintf(tail, sizeof(tail), ",%02d", frac);
  return (cents < 0 ? "-" : "") + grouped + tail;
}

// Quantities are shown as integers when possible: 3 -> "3", 1.5 -> "1,5".
std::string quantity(double q)
{
  if (std::fabs(q - std::lround(q)) < 1e-9)
    return std::to_string(std::lround(q));
  char buf[32];
  snprintf(buf, sizeof(buf), "%.1f", q);
  std::string s(buf);
  for (char &c : s)
    if (c == '.')
      c = ',';
  return s;
}

std::string percent(double rate)
{
  char buf[16];
  snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(std::lround(rate * 100)));
  return std::string(buf);
}

// ---------------------------------------------------------------------------
// Invoice data (fictional).
// ---------------------------------------------------------------------------
struct Item
{
  const char *title;
  const char *detail;
  double qty;
  double unit;
  double vat;
};

const Item ITEMS[NUM_ITEMS] = {
  {"API integration module", "Design and implementation of a REST API layer",
   1., 2400., 0.21},
  {"Performance audit", "Profiling and optimisation of the PDF pipeline",
   3., 850., 0.21},
  {"Priority support retainer", "Monthly retainer, January 2027",
   1., 450., 0.21},
  {"Training workshop", "Remote workshop, up to 8 attendees",
   2., 600., 0.10},
  {"Documentation pack", "User and administrator documentation, as PDF",
   1., 350., 0.10},
  {"Source code review", "Review of the migration branch, 2 days",
   2., 750., 0.21},
};

const char *INVOICE_NO = "INV-2026-0042";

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
  std::ostringstream cmd;
  cmd << width << " w " << rgb[0] << " " << rgb[1] << " " << rgb[2] << " RG "
      << num(x1) << " " << num(y1) << " m " << num(x2) << " " << num(y2)
      << " l S\n";
  page->add_command(cmd.str());
}

void set_fill(const paddlefish::PagePtr &page, const double rgb[3])
{
  page->set_color(NONSTROKING, rgb[0], rgb[1], rgb[2]);
}

// ---------------------------------------------------------------------------
// One invoice page. Both pages share the fonts and the watermark graphics
// state, which live in the document; this function only adds the page
// content.
// ---------------------------------------------------------------------------
void draw_invoice(const paddlefish::PagePtr &page, const TextFont &helv,
                  const TextFont &helv_bold, const TextFont &helv_oblique,
                  paddlefish::GraphicsStatePtr &watermark_gs,
                  paddlefish::GraphicsStatePtr &normal_gs,
                  bool is_copy)
{
  page->set_mediabox(0, 0, PAGE_W, PAGE_H);

  // Both color spaces used on the page: non-stroking for the fills below,
  // stroking for the rules (whose RGB components are set inline).
  page->set_colorspace(NONSTROKING, COLORSPACE_DEVICERGB);
  page->set_colorspace(STROKING, COLORSPACE_DEVICERGB);

  // Activate the shared normal graphics state on every page: both pages
  // then reference the same ExtGState objects, which is exactly the kind
  // of cross-page resource sharing this example wants to exercise.
  page->set_graphics_state(normal_gs);

  // -- All solid areas first, so the watermark below sits on top of the
  //    backgrounds but under the text. ------------------------------------
  fill_rect(page, 0, BAND_BOTTOM, PAGE_W, BAND_H, NAVY);
  fill_rect(page, MARGIN, TABLE_TOP - HEADER_H, RIGHT - MARGIN, HEADER_H,
            ACCENT);
  for (unsigned i = 0; i < NUM_ITEMS; i += 2)
  {
    double top = TABLE_TOP - HEADER_H - i * ROW_H;
    fill_rect(page, MARGIN, top - ROW_H, RIGHT - MARGIN, ROW_H, ZEBRA);
  }
  fill_rect(page, RIGHT - 250, TOTAL_BOX_BOTTOM, 250, TOTAL_BOX_H, TOTAL_BOX);

  // -- Translucent watermark on the copy page. ----------------------------
  if (is_copy)
  {
    // The graphics state carries the alpha; it is shared with the other
    // page, so the ExtGState object is written once for both.
    page->set_graphics_state(watermark_gs);
    set_fill(page, GRAY);

    // The matrix overload of add_text() draws with the current text state
    // but does not update it, so the font and size have to be selected
    // explicitly first (set_text_state() writes the /F Tf commands).
    paddlefish::TextStatePtr ts(page->get_text_state());
    ts->font_id = helv_bold.id;
    ts->font_size = 80;
    page->set_text_state(ts);

    // M_PI is not standard C++ (MSVC hides it), so spell the constant out.
    const double pi = 3.14159265358979323846;
    double angle = pi / 4.;
    double c = cos(angle), s = sin(angle);
    double width = text_width(helv_bold, "COPY", 80);
    // Rotate 45 degrees around the center of the page body.
    double e = PAGE_W / 2. - c * width / 2.;
    double f = 460. - s * width / 2.;
    double matrix[6] = {c, s, -s, c, e, f};
    page->add_text(matrix, std::string("COPY"));
    page->set_graphics_state(normal_gs);
  }

  // -- Header band. --------------------------------------------------------
  set_fill(page, WHITE);
  text_left(page, helv_bold, 16, MARGIN, BAND_TOP - 26,
            "PADDLEFISH SOFTWARE S.L.");
  text_left(page, helv_oblique, 9, MARGIN, BAND_TOP - 40,
            "Software development services");
  text_left(page, helv, 8.5, MARGIN, BAND_TOP - 53,
            "Calle de la Estructura 42 - 28000 Madrid - Spain");
  text_right(page, helv_bold, 24, RIGHT, BAND_TOP - 26, "INVOICE");
  set_fill(page, LIGHT);
  text_right(page, helv, 9.5, RIGHT, BAND_TOP - 43, INVOICE_NO);

  // -- Buyer block (left) and invoice metadata (right). --------------------
  set_fill(page, GRAY);
  text_left(page, helv_bold, 8, MARGIN, 716, "BILL TO");
  set_fill(page, DARK);
  text_left(page, helv_bold, 11.5, MARGIN, 700,
            "Northwind Trading GmbH");
  text_left(page, helv, 9, MARGIN, 688, "Hauptstrasse 15 - 10115 Berlin");
  text_left(page, helv, 9, MARGIN, 676, "Germany");
  text_left(page, helv, 9, MARGIN, 664, "VAT ID: DE000000000");

  const char *meta_labels[4] = {"Issue date", "Due date", "Payment terms",
                                "Currency"};
  const char *meta_values[4] = {"2026-12-27", "2027-01-26", "30 days net",
                                "EUR"};
  for (unsigned i = 0; i < 4; ++i)
  {
    double y = 716 - i * 14;
    set_fill(page, GRAY);
    text_left(page, helv, 9, RIGHT - 130, y, meta_labels[i]);
    set_fill(page, DARK);
    text_right(page, helv_bold, 9, RIGHT, y, meta_values[i]);
  }

  // -- Line-items table header. -------------------------------------------
  set_fill(page, WHITE);
  text_left(page, helv_bold, 8.5, COL_IDX, TABLE_TOP - 13.5, "#");
  text_left(page, helv_bold, 8.5, COL_DESC, TABLE_TOP - 13.5, "DESCRIPTION");
  text_right(page, helv_bold, 8.5, COL_QTY, TABLE_TOP - 13.5, "QTY");
  text_right(page, helv_bold, 8.5, COL_UNIT, TABLE_TOP - 13.5, "UNIT PRICE");
  text_right(page, helv_bold, 8.5, COL_VAT, TABLE_TOP - 13.5, "VAT");
  text_right(page, helv_bold, 8.5, RIGHT, TABLE_TOP - 13.5, "AMOUNT (EUR)");

  // -- Line items. ----------------------------------------------------------
  for (unsigned i = 0; i < NUM_ITEMS; ++i)
  {
    double top = TABLE_TOP - HEADER_H - i * ROW_H;
    const Item &item = ITEMS[i];

    set_fill(page, GRAY);
    text_left(page, helv, 8.5, COL_IDX, top - 16,
              std::to_string(i + 1));
    set_fill(page, DARK);
    text_left(page, helv_bold, 9.5, COL_DESC, top - 12.5, item.title);
    set_fill(page, GRAY);
    text_left(page, helv_oblique, 8, COL_DESC, top - 24, item.detail);
    text_right(page, helv, 9.5, COL_QTY, top - 12.5, quantity(item.qty));
    text_right(page, helv, 9.5, COL_UNIT, top - 12.5, money(item.unit));
    text_right(page, helv, 9.5, COL_VAT, top - 12.5, percent(item.vat));
    set_fill(page, DARK);
    text_right(page, helv_bold, 9.5, RIGHT, top - 12.5,
               money(item.qty * item.unit));
    line(page, MARGIN, top - ROW_H, RIGHT, top - ROW_H, 0.5, RULE);
  }

  // -- Totals. --------------------------------------------------------------
  double subtotal = 0., vat21 = 0., vat10 = 0.;
  for (unsigned i = 0; i < NUM_ITEMS; ++i)
  {
    double amount = ITEMS[i].qty * ITEMS[i].unit;
    subtotal += amount;
    if (ITEMS[i].vat > 0.15)
      vat21 += amount * ITEMS[i].vat;
    else
      vat10 += amount * ITEMS[i].vat;
  }
  double total = subtotal + vat21 + vat10;

  const char *totals_labels[3] = {"Subtotal (excl. VAT)", "VAT 21%",
                                  "VAT 10%"};
  std::string totals_values[3] = {money(subtotal), money(vat21),
                                  money(vat10)};
  for (unsigned i = 0; i < 3; ++i)
  {
    double y = TOTALS_ROW1 - i * 16;
    set_fill(page, i == 0 ? DARK : GRAY);
    text_right(page, helv, 9.5, TOTALS_LABEL_RIGHT, y, totals_labels[i]);
    set_fill(page, DARK);
    text_right(page, helv_bold, 9.5, RIGHT, y, totals_values[i]);
  }
  line(page, RIGHT - 250, TOTALS_SEP, RIGHT, TOTALS_SEP, 0.7, RULE);
  set_fill(page, NAVY);
  text_left(page, helv_bold, 12.5, RIGHT - 242, TOTAL_BOX_BOTTOM + 16,
            "TOTAL EUR");
  set_fill(page, ACCENT_TEXT);
  text_right(page, helv_bold, 13.5, RIGHT - 10, TOTAL_BOX_BOTTOM + 16,
             money(total));

  // -- Payment details and notes (left column, aligned with the totals). ---
  set_fill(page, GRAY);
  text_left(page, helv_bold, 8, MARGIN, TOTALS_ROW1, "PAYMENT DETAILS");
  set_fill(page, DARK);
  text_left(page, helv, 9, MARGIN, TOTALS_ROW1 - 14,
            "Bank: Banco Ficticio Europeo");
  text_left(page, helv, 9, MARGIN, TOTALS_ROW1 - 27,
            "IBAN: ES00 0000 0000 0000 0000 0000");
  text_left(page, helv, 9, MARGIN, TOTALS_ROW1 - 40, "BIC: FAKEESXX");
  text_left(page, helv, 9, MARGIN, TOTALS_ROW1 - 53,
            std::string("Reference: ") + INVOICE_NO);
  set_fill(page, GRAY);
  text_left(page, helv_bold, 8, MARGIN, TOTAL_BOX_BOTTOM + 8, "NOTES");
  set_fill(page, DARK);
  text_left(page, helv_oblique, 8.5, MARGIN, TOTAL_BOX_BOTTOM - 6,
            "Payment is due within 30 days to the account above.");
  text_left(page, helv_oblique, 8.5, MARGIN, TOTAL_BOX_BOTTOM - 18,
            "This invoice is a fictional example; all data is invented.");

  // -- Footer. ---------------------------------------------------------------
  line(page, MARGIN, 66, RIGHT, 66, 0.5, RULE);
  set_fill(page, GRAY);
  text_left(page, helv_oblique, 7.5, MARGIN, 54,
            "Generated by Paddlefish. All data in this invoice is fictional.");
  text_right(page, helv, 7.5, RIGHT, 54,
             is_copy ? "PAGE 2 / 2" : "PAGE 1 / 2");
}

} // namespace

int main()
{
  paddlefish::DocumentPtr d(new paddlefish::Document());

  paddlefish::Info &info = d->get_info();
  info.title = "Invoice example";
  info.author = "Luis";

  // Standard-14 fonts: available in every viewer, no embedding, and no
  // STB dependency, so this example builds in all configurations.
  TextFont helv = {d->add_standard_type1_font("Helvetica"),
                   WIDTHS_HELVETICA};
  TextFont helv_bold = {d->add_standard_type1_font("Helvetica-Bold"),
                        WIDTHS_HELVETICA_BOLD};
  TextFont helv_oblique = {d->add_standard_type1_font("Helvetica-Oblique"),
                           WIDTHS_HELVETICA};

  // The graphics states must be registered in the document, which assigns
  // their object number; only then can pages reference them. The watermark
  // renders its fill text at 30% opacity, and normal_gs restores full
  // opacity afterwards. Both states are shared by the two pages, so each
  // ExtGState object is written only once.
  paddlefish::GraphicsStatePtr watermark_gs = d->add_graphics_state();
  watermark_gs->nonstroking_alpha = 0.30;
  paddlefish::GraphicsStatePtr normal_gs = d->add_graphics_state();

  paddlefish::PagePtr page1(new paddlefish::Page());
  draw_invoice(page1, helv, helv_bold, helv_oblique, watermark_gs, normal_gs,
               false);
  d->push_back_page(page1);

  paddlefish::PagePtr page2(new paddlefish::Page());
  draw_invoice(page2, helv, helv_bold, helv_oblique, watermark_gs, normal_gs,
               true);
  d->push_back_page(page2);

  try
  {
    std::ofstream f("invoice.pdf",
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

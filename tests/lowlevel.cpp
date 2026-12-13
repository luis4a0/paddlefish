#include <paddlefish/cid_to_gid.h>
#include <paddlefish/flate.h>
#include <paddlefish/resources_dict.h>
#include <paddlefish/util.h>
#ifdef PADDLEFISH_USE_STB_TRUETYPE
#include <paddlefish/truetype.h>
#endif

#include <cstdio>
#include <exception>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <filesystem>
#include <random>

namespace {

int fail(const std::string &message){ std::cerr << message << '\n'; return 1; }
bool contains(const std::string &h, const std::string &n){ return h.find(n) != std::string::npos; }

std::string make_temp_path(const std::string &suffix)
{
  static unsigned counter = 0;
  const std::filesystem::path candidate =
      std::filesystem::temp_directory_path() /
      ("paddlefish-low-" + std::to_string(std::random_device{}()) + "-" +
       std::to_string(counter++) + suffix);
  return candidate.string();
}
struct TempFile { std::string path; explicit TempFile(const std::string&p):path(p){} ~TempFile(){ if(!path.empty()) std::remove(path.c_str()); } };

bool write_file(const std::string &path, const std::string &contents){
  std::ofstream out(path.c_str(), std::ios::binary);
  out.write(contents.data(), static_cast<std::streamsize>(contents.size()));
  return out.good();
}

std::string read_file(const std::string &path)
{
  std::ifstream in(path.c_str(), std::ios::binary);
  std::ostringstream ss; ss << in.rdbuf(); return ss.str();
}

} // namespace

int main()
{
  // cid_to_gid default map sanity
  const std::string map = paddlefish::cid_to_gid::default_map();
  if (map.size() != 0x20000) return fail("default CIDToGIDMap size wrong");
  if ((unsigned char)map[0] != 0x00) return fail("default map first byte wrong");

#ifdef PADDLEFISH_USE_STB_TRUETYPE
  {
    const std::string font_path = PADDLEFISH_TEST_FONT;
    paddlefish::TrueTypeFontPtr font;
    try {
      font = paddlefish::TrueTypeFontPtr(new paddlefish::TrueTypeFont(font_path));
    } catch (const std::exception &e) {
      return fail(std::string("failed to load test font: ") + e.what());
    }
    const std::string cmap = paddlefish::cid_to_gid::create_map(font);
    if (cmap.empty()) return fail("create_map returned empty");
    // map must be 2*(last_char+1) bytes
    const size_t expected = 2 * (static_cast<size_t>(font->get_last_char()) + 1);
    if (cmap.size() != expected) return fail("create_map size wrong");
    // at least some entries should be non-zero for a real font
    bool has_nonzero = false;
    for (size_t i = 0; i < cmap.size(); ++i) { if (cmap[i] != 0) { has_nonzero = true; break; } }
    if (!has_nonzero) return fail("create_map produced all-zero map");

    // null font -> empty
    if (!paddlefish::cid_to_gid::create_map(paddlefish::TrueTypeFontPtr()).empty())
      return fail("create_map(null) should be empty");
  }
#endif

  // resources_dict
  paddlefish::ResourcesDict r;
  r.add_font(10); r.add_font(10); r.add_font(11);
  r.add_colorspace(0); r.add_colorspace(3); r.add_colorspace(3);
  r.add_pattern(7);
  r.add_graphics_state(2);
  r.add_shading(4);
  r.add_image(9);
  const std::string rs = r.to_string();
  if (!contains(rs, "/Font <<")) return fail("font dict missing");
  if (!contains(rs, "/F10 10 0 R")) return fail("F10 missing");
  if (!contains(rs, "/F11 11 0 R")) return fail("F11 missing");
  if (rs.find("/CS0 0 0 R") != std::string::npos) return fail("device colorspace 0 should not be added");
  if (!contains(rs, "/CS3 3 0 R")) return fail("CS3 missing");
  if (!contains(rs, "/Pt7 7 0 R")) return fail("pattern missing");
  if (!contains(rs, "/s2 2 0 R")) return fail("gstate missing");
  if (!contains(rs, "/sh4 4 0 R")) return fail("shading missing");
  if (!contains(rs, "/Im9 9 0 R")) return fail("image missing");

#ifdef PADDLEFISH_USE_ZLIB
  // deflate file round-trip via deflate_file_to_stream
  const std::string in_path = make_temp_path(".txt");
  const std::string out_path = make_temp_path(".z");
  if (in_path.empty() || out_path.empty()) return fail("temp path failed");
  TempFile inf(in_path); TempFile outf(out_path);
  const std::string payload = std::string(512, 'z') + "tail";
  if (!write_file(in_path, payload)) return fail("write input failed");

  std::ofstream out(out_path.c_str(), std::ios::binary);
  if (!out.good()) return fail("open out failed");
  paddlefish::flate::deflate_file_to_stream(out, in_path);
  out.close();

  const std::string compressed = read_file(out_path);
  if (compressed.empty()) return fail("compressed file empty");
  if (compressed == payload) return fail("file was not compressed");
  const std::string inflated = paddlefish::flate::inflate_string(compressed, 20);
  if (inflated != payload) return fail("deflate_file roundtrip failed");

  // deflate_buffer_to_stream / deflate_buffer_to_buffer
  std::ostringstream zstream;
  char buf[] = "abcabcabcabcabcabc";
  paddlefish::flate::deflate_buffer_to_stream(zstream, buf, (unsigned)sizeof(buf)-1);
  const std::string z2 = zstream.str();
  if (z2.empty()) return fail("buffer_to_stream empty");
  if (paddlefish::flate::inflate_string(z2, 10) != std::string(buf)) return fail("buffer_to_stream roundtrip failed");

  char dst[256];
  unsigned n = paddlefish::flate::deflate_buffer_to_buffer(buf, (unsigned)sizeof(buf)-1, dst, sizeof(dst));
  if (n == 0 || n > sizeof(dst)) return fail("deflate_buffer_to_buffer bad size");
  const std::string z3(dst, dst + n);
  if (paddlefish::flate::inflate_string(z3, 10) != std::string(buf)) return fail("buffer_to_buffer roundtrip failed");

  bool undersized_threw = false;
  try
  {
    char small_dst[1];
    (void)paddlefish::flate::deflate_buffer_to_buffer(
        buf, (unsigned)sizeof(buf)-1, small_dst, sizeof(small_dst));
  }
  catch (const std::exception &)
  {
    undersized_threw = true;
  }
  if (!undersized_threw) return fail("deflate_buffer_to_buffer should throw for undersized destination");

  // invalid inflate input should not crash; result is undefined but call should be safe-ish.
  // inflate_string currently returns what it could decode (may be empty).
  (void)paddlefish::flate::inflate_string("not-a-zlib-stream", 2);
#else
  (void)make_temp_path; (void)write_file; (void)read_file;
#endif

  return 0;
}

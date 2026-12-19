#include <paddlefish/file_stream.h>
#include <paddlefish/image.h>

#include <cstdio>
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
      ("paddlefish-img-" + std::to_string(std::random_device{}()) + "-" +
       std::to_string(counter++) + suffix);
  return candidate.string();
}
struct TempFile { std::string path; explicit TempFile(const std::string&p):path(p){} ~TempFile(){ if(!path.empty()) std::remove(path.c_str()); } };

bool write_file(const std::string &path, const std::string &contents){
  std::ofstream out(path.c_str(), std::ios::binary);
  out.write(contents.data(), static_cast<std::streamsize>(contents.size()));
  return out.good();
}

} // namespace

int main()
{
  // FileStream: raw
  const std::string raw_path = make_temp_path(".bin");
  if (raw_path.empty()) return fail("temp path failed");
  TempFile rawf(raw_path);
  if (!write_file(raw_path, "hello-file-stream")) return fail("write raw failed");

  paddlefish::FileStream raw(raw_path, "/Foo /Bar", false);
  if (raw.uses_flate()) return fail("raw FileStream should not use flate");
  raw.set_object_number(10);
  if (raw.get_object_number() != 10) return fail("object number not set");
  std::ostringstream raw_out;
  raw.to_stream(raw_out);
  const std::string raw_s = raw_out.str();
  if (!contains(raw_s, "/Foo /Bar")) return fail("extra header missing");
  if (!contains(raw_s, "hello-file-stream")) return fail("file contents missing");
  if (!contains(raw_s, "/Length 11 0 R")) return fail("length ref missing");
  std::ostringstream len_out;
  raw.length_to_stream(len_out);
  if (!contains(len_out.str(), "11 0 obj")) return fail("length object missing");

#ifdef PADDLEFISH_USE_ZLIB
  // FileStream: flate
  const std::string flate_path = make_temp_path(".txt");
  if (flate_path.empty()) return fail("temp path failed");
  TempFile ff(flate_path);
  const std::string payload(200, 'A');
  if (!write_file(flate_path, payload)) return fail("write flate failed");
  paddlefish::FileStream fl(flate_path, "", true);
  if (!fl.uses_flate()) return fail("flate FileStream should use flate");
  fl.set_object_number(20);
  std::ostringstream fl_out;
  fl.to_stream(fl_out);
  const std::string fl_s = fl_out.str();
  if (!contains(fl_s, "/Filter [/FlateDecode]")) return fail("flate filter missing");
  if (contains(fl_s, payload)) return fail("flate payload should be compressed");
  std::ostringstream fl_len;
  fl.length_to_stream(fl_len);
  if (!contains(fl_len.str(), "21 0 obj")) return fail("flate length object missing");
#endif

  // Image raw write_image_stream / soft mask write
  const unsigned char pixels[] = {255,0,0, 0,255,0};
  double matrix[6] = {1,0,0,1,0,0};
  paddlefish::Image raw_img(pixels, false, 8, 3, 2, 1, matrix, 0, false);
  raw_img.set_object_number(30);
  std::ostringstream img_body;
  raw_img.to_stream(img_body);
  if (!contains(img_body.str(), "/Im30 Do")) return fail("image Do missing");
  std::ostringstream img_stream;
  unsigned written = raw_img.write_image_stream(img_stream);
  if (written != 6) return fail("raw image wrote unexpected byte count");
  if (img_stream.str().size() != 6) return fail("raw image stream size wrong");

  // Soft mask + raw with mask flag
  const unsigned char soft[] = {255, 0};
  paddlefish::Image with_mask(pixels, true, 8, 3, 2, 1, matrix, 0, false);
  paddlefish::Image mask_img(soft, 8, 1, matrix, NULL, false);
  // write image object including SMask reference
  with_mask.set_object_number(40);
  std::ostringstream obj;
  with_mask.write_image(obj, 40);
  const std::string obj_s = obj.str();
  if (!contains(obj_s, "/SMask 42 0 R")) return fail("SMask reference missing");
  if (!contains(obj_s, "/Length 41 0 R")) return fail("image length ref missing");

  // JPEG image path (file-backed)
  const std::string jpg_path = make_temp_path(".jpg");
  if (jpg_path.empty()) return fail("temp jpg path failed");
  TempFile jpgf(jpg_path);
  {
    std::ofstream jf(jpg_path.c_str(), std::ios::binary);
    const unsigned char hdr[] = {0xFF,0xD8,0xFF,0xE0,'J','F','I','F',0x00,0xFF,0xD9};
    jf.write(reinterpret_cast<const char*>(hdr), sizeof(hdr));
    if (!jf.good()) return fail("write jpg failed");
  }
  paddlefish::Image jpg(10, 20, matrix, jpg_path, 0, false);
  jpg.set_object_number(50);
  std::ostringstream jpg_obj;
  jpg.write_image(jpg_obj, 50);
  const std::string jpg_s = jpg_obj.str();
  if (!contains(jpg_s, "/DCTDecode")) return fail("jpeg DCTDecode missing");
  if (!contains(jpg_s, "/Width 10") || !contains(jpg_s, "/Height 20")) return fail("jpeg dimensions missing");
  std::ostringstream jpg_stream;
  unsigned jpg_written = jpg.write_image_stream(jpg_stream);
  if (jpg_written != 11) return fail("jpeg stream byte count wrong");

#ifdef PADDLEFISH_USE_ZLIB
  // Raw deflated image
  paddlefish::Image deflated(pixels, false, 8, 3, 2, 1, matrix, 0, true);
  deflated.set_object_number(60);
  std::ostringstream def_obj;
  deflated.write_image(def_obj, 60);
  if (!contains(def_obj.str(), "/FlateDecode")) return fail("deflated image missing FlateDecode");
  std::ostringstream def_stream;
  unsigned def_written = deflated.write_image_stream(def_stream);
  if (def_written == 0) return fail("deflated image wrote nothing");
#endif

  return 0;
}

#include <paddlefish/flate.h>
#include <paddlefish/file_stream.h>

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
int fail(const std::string &m){ std::cerr << m << '\n'; return 1; }
}

int main()
{
  // FileStream to_stream throws on missing file (non-flate path).
  {
    paddlefish::FileStream fs("/tmp/opencode/no-such-paddlefish-file.bin", "", false);
    fs.set_object_number(1);
    std::ostringstream out;
    bool threw = false;
    try { fs.to_stream(out); }
    catch (const std::exception &) { threw = true; }
    if (!threw) return fail("FileStream missing file should throw");
  }

#ifdef PADDLEFISH_USE_ZLIB
  {
    std::ostringstream out;
    bool threw = false;
    try {
      paddlefish::flate::deflate_file_to_stream(out,
          "/tmp/opencode/no-such-paddlefish-file.bin");
    } catch (const std::exception &) {
      threw = true;
    }
    if (!threw) return fail("deflate_file_to_stream missing file should throw");
  }

  // Bad/invalid inflate input should not crash (may return empty/partial result).
  {
    const std::string out = paddlefish::flate::inflate_string("not-a-zlib-stream", 2);
    (void)out;
  }
#endif

  return 0;
}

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

#include <paddlefish/document.h>
#include <paddlefish/info.h>
#include <paddlefish/version.h>

#include <exception>
#include <iostream>
#include <sstream>
#include <string>

namespace {

int fail(const std::string &message)
{
  std::cerr << message << '\n';
  return 1;
}

std::string expected_version()
{
  return std::to_string(PADDLEFISH_VERSION_MAJOR) + '.' +
    std::to_string(PADDLEFISH_VERSION_MINOR) + '.' +
    std::to_string(PADDLEFISH_VERSION_PATCH);
}

std::string expected_platform()
{
#ifdef PADDLEFISH_WINDOWS
  return "Windows";
#elif defined(PADDLEFISH_MACOS)
  return "Mac";
#elif defined(PADDLEFISH_LINUX)
  return "Linux";
#elif defined(PADDLEFISH_FREEBSD)
  return "FreeBSD";
#else
  return "unknown";
#endif
}

} // namespace

int main()
{
  const std::string version = expected_version();

  if (paddlefish::version() != version)
    return fail("paddlefish::version() reported " + paddlefish::version() +
                ", expected " + version);

  if (paddlefish::version_patchlevel() != PADDLEFISH_VERSION_PATCH)
    return fail("paddlefish::version_patchlevel() is wrong");

  paddlefish::Document document;
  std::ostringstream stream;
  try
  {
    document.to_stream(stream);
  }
  catch (const std::exception &error)
  {
    return fail(std::string("Unable to generate the document: ") +
                error.what());
  }

  const std::string producer =
    "/Producer (Paddlefish " + version + ' ' + expected_platform() + ")";
  if (stream.str().find(producer) == std::string::npos)
    return fail("The generated PDF does not contain: " + producer);

  return 0;
}

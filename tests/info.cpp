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

#include <paddlefish/document.h>
#include <paddlefish/info.h>
#include <paddlefish/version.h>

#include <cstddef>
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

bool all_digits(const std::string &text, std::size_t first, std::size_t count)
{
  if (first > text.size() || count > text.size() - first)
    return false;

  for (std::size_t i = 0; i < count; ++i)
  {
    if (text[first + i] < '0' || text[first + i] > '9')
      return false;
  }

  return true;
}

int decimal(const std::string &text, std::size_t first, std::size_t count)
{
  int value = 0;
  for (std::size_t i = 0; i < count; ++i)
    value = 10 * value + (text[first + i] - '0');

  return value;
}

// PDF dates are D:YYYYMMDDHHmmSSOHH'mm'. paddlefish::Info writes UTC dates
// with Z as the offset.
bool valid_utc_pdf_date(const std::string &date)
{
  if (date.size() != 17 || date.compare(0, 2, "D:") != 0 || date.back() != 'Z' ||
      !all_digits(date, 2, 14))
    return false;

  const int month = decimal(date, 6, 2);
  const int day = decimal(date, 8, 2);
  const int hour = decimal(date, 10, 2);
  const int minute = decimal(date, 12, 2);
  const int second = decimal(date, 14, 2);

  return month >= 1 && month <= 12 && day >= 1 && day <= 31 &&
         hour <= 23 && minute <= 59 && second <= 60;
}

} // namespace

int main()
{
  const std::string version = expected_version();

  if (paddlefish::version_major() != PADDLEFISH_VERSION_MAJOR)
    return fail("paddlefish::version_major() is wrong");

  if (paddlefish::version_minor() != PADDLEFISH_VERSION_MINOR)
    return fail("paddlefish::version_minor() is wrong");

  if (paddlefish::version_patchlevel() != PADDLEFISH_VERSION_PATCH)
    return fail("paddlefish::version_patchlevel() is wrong");

  if (paddlefish::version() != version)
    return fail("paddlefish::version() reported " + paddlefish::version() +
                ", expected " + version);

  const std::string producer =
    "Paddlefish " + version + ' ' + expected_platform();

  paddlefish::Info info;
  if (info.producer != producer)
    return fail("Info reported producer " + info.producer +
                ", expected " + producer);

  if (!info.title.empty() || !info.author.empty() || !info.subject.empty() ||
      !info.keywords.empty() || !info.creator.empty() ||
      !info.mod_date.empty())
    return fail("Info did not initialize its optional fields to empty strings");

  if (!valid_utc_pdf_date(info.creation_date))
    return fail("Info made an invalid creation date: " + info.creation_date);

  const paddlefish::Info::date current_date = info.current_date();
  if (!valid_utc_pdf_date(current_date))
    return fail("Info::current_date() made an invalid date: " + current_date);

  paddlefish::Document document;
  paddlefish::Info &document_info = document.get_info();

  if (document_info.producer != producer)
    return fail("The document has the wrong default producer");

  if (!valid_utc_pdf_date(document_info.creation_date))
    return fail("The document made an invalid creation date");

  document_info.title = "Info test title";
  document_info.author = "Luis Penaranda";
  document_info.subject = "Info coverage";
  document_info.keywords = "pdf info version";
  document_info.creator = "info test";
  document_info.mod_date = "D:20260102030405Z";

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

  const std::string output = stream.str();
  const std::string expected_entries[] = {
    "/Title (" + document_info.title + ")",
    "/Author (" + document_info.author + ")",
    "/Subject (" + document_info.subject + ")",
    "/Keywords (" + document_info.keywords + ")",
    "/Creator (" + document_info.creator + ")",
    "/Producer (" + producer + ")",
    "/CreationDate (" + document_info.creation_date + ")",
    "/ModDate (" + document_info.mod_date + ")"
  };

  for (const std::string &entry : expected_entries)
  {
    if (output.find(entry) == std::string::npos)
      return fail("The generated PDF does not contain: " + entry);
  }

  return 0;
}

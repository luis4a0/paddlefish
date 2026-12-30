# Changelog

All notable changes to this project will be documented in this file.

The format is based on Keep a Changelog, and this project follows Semantic
Versioning.

## [Unreleased]

### Added
- Three examples, each with a check script that runs it and asserts on the
  PDF it produces: a two-page A4 invoice, a sheet of shipping labels with
  Code 128 barcodes, and a one-page report (PR #15).
- The report example is the first to embed TrueType fonts: it measures
  every string with the metrics read from the embedded Open Sans subsets
  instead of a width table typed by hand, and paints its header band with
  an axial shading built from an exponential interpolation function. It
  and its test are gated on `PADDLEFISH_USE_STB_TRUETYPE` (PR #15).

### Fixed
- TrueType subsetting: the sfnt table directory now records the real table
  lengths instead of the sizes padded to a 4-byte boundary, so `loca`
  declares exactly `(numGlyphs + 1) * entry size` and readers such as
  Ghostscript no longer warn about a table that looks longer than the font
  (PR #14).

## [1.0.0] - 2026-12-27

First stable release: the public API is considered stable, and breaking
changes will increment the major version from here on.

### Changed
- Relicensed from GPL-3.0-or-later to LGPL-2.1-or-later (PR #11):
  applications may now link Paddlefish under any terms, including
  proprietary ones, while modifications to the library itself must remain
  under this license. Earlier release tags still carry the
  GPL-3.0-or-later headers they were created with.
- CMakeLists.txt is the single source of truth for the version;
  scripts/set-version.sh keeps the Debian, RPM, Arch and FreeBSD packaging
  in sync.
- The default branch is now `main` instead of `master`.
- Releases upload only installable package files.

### Fixed
- Windows package build: version extraction runs under bash, so the ZIP
  and MSIX packages carry the right version.
- Packaging builds broken by the version templates.

## [0.9.14] - 2026-12-24

### Added
- Distribution packaging: RPM, Arch, FreeBSD and Windows (ZIP + MSIX)
  packages built in CI (PRs #4-#7).
- Community files: bug/feature issue templates, `CONTRIBUTING.md`,
  `SECURITY.md` (PR #8).
- Sanitizer CI job (ASan/UBSan) covering the library, examples, tests and the
  install-tree consumer (PR #9).

### Fixed
- Memory leak in the `Image` destructor (PR #9).
- Memory leaks in `flate` `inflate_string` and `deflate_buffer_to_stream`
  (PR #9).

## [0.9.13] - 2026-12-21

### Added
- GitHub Actions CI covering Linux, macOS, Windows and FreeBSD (PR #1).
- Installable CMake package (`paddlefish::paddlefish`) with generated config
  and version files.
- pkg-config metadata (`paddlefish.pc`).
- License and third-party notices.
- Install-tree consumer smoke test in CI.
- Debian packaging with `deb` builds in CI for amd64 and arm64 (PR #3).
- Complete STB Image JPEG support: `COLORSPACE_AUTO` for explicit-size
  overloads, CMYK/Adobe inference and decode fixes, example coverage.

### Changed
- Install layout now uses GNUInstallDirs for libraries, headers and resources.
- CMake floor first raised to 3.22, then lowered to 3.16 (Ubuntu 20.04 /
  Debian 11 compatibility).

### Fixed
- Test fixes for zlib-enabled builds.
- `deflate_buffer_to_buffer` length overwrite.

## [0.9.12] - 2026-12-14

### Added
- TrueType subsetting corner-case and edge-case tests.
- STB Image JPEG helpers: image size and colorspace detection, with
  documentation.

## [0.9.11] - 2026-12-08

### Added
- TrueType subsetting groundwork: `glyf` subset program builder, subset
  embedding API plumbing, and font usage tracking for subset embedding.
- Broad unit-test coverage: core PDF objects, document integration, page
  drawing and resources, image and file streams, low-level utilities and
  negative paths.

### Changed
- Hardened TrueType loading and font metadata; documented TrueType
  subsetting.

## [0.9.10] - 2026-12-05

### Added
- TrueType font support: embedding TrueType fonts in PDFs with CID/GID
  mapping, character widths and metrics, and font name lookup, backed by the
  vendored STB TrueType library and covered by regression tests.

## [0.9.9] - 2022-05-21

First version recorded in the build system: `CMakeLists.txt` carries
`project(paddlefish VERSION 0.9.9)`, the shared library soname derives from
it, and the `version_major()` / `version_minor()` / `version_patchlevel()` /
`version()` API reports it. This version stayed current until 2026-12-05.

### Added
- CMake build with library, examples, install target and soname versioning;
  it replaced the hand-written `Makefile`.
- Public headers under `include/` with the umbrella header
  `paddlefish/paddlefish.h`.
- Version API (`version_major()`, `version_minor()`, `version_patchlevel()`,
  `version()`).
- Paddlefish version and platform written to the PDF `/Info` dictionary.
- Installation of the `resources/` directory.
- Platform support for Windows, FreeBSD and Clang/C++17 builds.

### Changed
- Sources relocated to `src/`, public headers to `include/`.
- Errors are reported by throwing exceptions instead of embedding cryptic
  messages in the PDF.

### Fixed
- Compilation warnings, including C++20 warnings, and builds with current
  CMake and modern compilers.

## [0.9.0] - [0.9.8] - before 2022-05-21

No tag, GitHub release or version string from these releases survives: the
repository currently has no releases and no tags, and the earliest available
clone (2026-03-06) never contained any. This entry therefore groups the
pre-versioning history still recoverable from git (2020-07-11 to
2022-05-20).

### Added
- Initial library core: documents, pages, fonts, images, color spaces,
  flate compression, content streams and graphics state.
- Examples: basic, blank page, indexed and pattern images, and libjpeg
  usage.
- Hand-written `Makefile` with an `install` target; README and TODO
  documentation.

### Changed
- `Tests` renamed to `examples`.

### Removed
- The `empdfer` example (its functionality lives in the separate empdfer
  project).

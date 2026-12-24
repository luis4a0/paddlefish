# Changelog

All notable changes to this project will be documented in this file.

The format is based on Keep a Changelog, and this project follows Semantic
Versioning.

## [Unreleased]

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

### Fixed
- Build with current CMake and modern compilers; removed C++20 warnings.

## [0.9.0] - 2022-10-01

- Initial public releases. Changes before 0.9.10 are grouped in this entry;
  earlier detail is available in the git log.

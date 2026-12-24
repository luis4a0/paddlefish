# Changelog

All notable changes to this project will be documented in this file.

The format is based on Keep a Changelog, and this project follows Semantic
Versioning.

## [Unreleased]

## [0.9.14] - 2026-12-24

### Added
- Distribution packaging: Debian, RPM, Arch, FreeBSD and Windows (ZIP + MSIX)
  packages built in CI (PRs #3-#7).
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
- Installable CMake package (`paddlefish::paddlefish`) with generated config
  and version files.
- pkg-config metadata (`paddlefish.pc`).
- License and third-party notices.
- Install-tree consumer smoke test in CI.

### Changed
- Install layout now uses GNUInstallDirs for libraries, headers and resources.
- CMake minimum version lowered to 3.16 (Ubuntu 20.04/Debian 11 compatibility).

## [0.9.12] - 2026-12-14

### Added
- GitHub Actions CI (Linux, macOS, Windows, FreeBSD) and CMake 3.22 floor.
- Test fixes for zlib-enabled builds.

## [0.9.0] - 2022-10-01

- Initial public releases.

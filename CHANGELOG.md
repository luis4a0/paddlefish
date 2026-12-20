# Changelog

All notable changes to this project will be documented in this file.

The format is based on Keep a Changelog, and this project follows Semantic
Versioning.

## [Unreleased]

### Added
- Installable CMake package (`paddlefish::paddlefish`) with generated config
  and version files.
- pkg-config metadata (`paddlefish.pc`).
- License and third-party notices.
- Install-tree consumer smoke test in CI.

### Changed
- Install layout now uses GNUInstallDirs for libraries, headers and resources.

## [0.9.12] - 2026-12-14

### Added
- GitHub Actions CI (Linux, macOS, Windows, FreeBSD) and CMake 3.22 floor.
- Test fixes for zlib-enabled builds.

## [0.9.0] - 2022-10-01

- Initial public releases.

Name:           paddlefish
Version:        1.0.0
Release:        1%{?dist}
Summary:        Lightweight C++ library for creating PDF files

License:        LGPL-2.1-or-later AND MIT AND OFL-1.1
URL:            https://github.com/luis4a0/paddlefish
Source0:        %{name}-%{version}.tar.gz

Requires:       %{name}-libs%{?_isa} = %{version}-%{release}

BuildRequires:  cmake >= 3.16
BuildRequires:  gcc-c++
BuildRequires:  zlib-devel
# The build flags and the debuginfo/debugsource machinery come from this
# package; it is preinstalled on Fedora but not on minimal EL images.
BuildRequires:  redhat-rpm-config

%description
Paddlefish is a simple C++ library that generates PDF 1.4 documents. It
supports standard Type 1 fonts, TrueType fonts, images and color profiles,
with an intentionally small object model.

%package libs
Summary:        Runtime library for creating PDF files

%description libs
Paddlefish is a simple C++ library that generates PDF 1.4 documents.

This package contains the shared library.

%package devel
Summary:        Development files for Paddlefish
Requires:       %{name}-libs%{?_isa} = %{version}-%{release}
Requires:       zlib-devel

%description devel
Paddlefish is a simple C++ library that generates PDF 1.4 documents.

This package contains the headers, CMake package configuration, pkg-config
metadata and resources needed to build programs that use Paddlefish.

%prep
%autosetup
# The STB and Open Sans license texts both need an unambiguous file name so
# that they can be shipped in the license directory next to the main LGPL
# text (both files are called LICENSE in the source tree).
cp 3rd-party/stb/LICENSE stb-MIT-LICENSE
cp 3rd-party/opensans/OFL.txt opensans-OFL-LICENSE.txt

%build
# rpm only exports its compiler flags to the build scriptlet on newer
# distributions; on EL9 they are not in the environment, cmake then builds
# without -g and the debuginfo/debugsource packages come out empty. Pass
# them explicitly (this is what the cmake macro from redhat-rpm-config
# does). Note: do not mention any macro name here, rpm expands macros
# inside comments too and a stray expansion breaks the scriptlet.
export CFLAGS="%{build_cflags}"
export CXXFLAGS="%{build_cxxflags}"
export LDFLAGS="%{build_ldflags}"
# CMAKE_INSTALL_LIBDIR is deliberately left to GNUInstallDirs: it resolves
# to lib64 on Fedora, and an absolute value would break the
# install_tree_consumer test, which relocates the tree with
# `cmake --install --prefix`.
cmake -S . -B build \
      -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_INSTALL_PREFIX=%{_prefix} \
      -DBUILD_SHARED_LIBS=ON \
      -DPADDLEFISH_BUILD_TESTS=ON \
      -DPADDLEFISH_BUILD_EXAMPLES=OFF \
      -DPADDLEFISH_USE_ZLIB=ON \
      -DPADDLEFISH_USE_STB_TRUETYPE=ON \
      -DPADDLEFISH_USE_STB_IMAGE=ON
cmake --build build --parallel $(nproc)

%check
ctest --test-dir build --output-on-failure

%install
DESTDIR=%{buildroot} cmake --install build

%files
%license LICENSE THIRD_PARTY_NOTICES
%doc CHANGELOG.md README.md

%files libs
# The shared library embeds the vendored STB headers (MIT); the Open Sans
# font (OFL-1.1) ships as test/example data in the source package.
%license LICENSE stb-MIT-LICENSE opensans-OFL-LICENSE.txt
# The versioned soname files (libpaddlefish.so.N and the fully versioned
# target) belong here; the bare development symlink is owned by -devel, so
# the glob must not match it.
%{_libdir}/libpaddlefish.so.*

%files devel
%license LICENSE
%{_includedir}/paddlefish/
%{_libdir}/libpaddlefish.so
%{_libdir}/cmake/paddlefish/
%{_libdir}/pkgconfig/paddlefish.pc
%{_datadir}/paddlefish/resources/

%changelog
* Sun Dec 27 2026 Luis Peñaranda <luis.penaranda@gmx.com> - 1.0.0-1
- First stable release; relicense to LGPL-2.1-or-later.
* Thu Dec 24 2026 Luis Peñaranda <luis.penaranda@gmx.com> - 0.9.14-1
- Sanitizer CI job (ASan/UBSan) covering library, examples and tests.
- Fix memory leaks in Image destructor and flate inflate/deflate paths.
* Mon Dec 21 2026 Luis Peñaranda <luis.penaranda@gmx.com> - 0.9.13-1
- Initial RPM packaging.
- Build with system zlib, the vendored STB headers and the Open Sans font.

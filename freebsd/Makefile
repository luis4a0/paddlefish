# $FreeBSD: head/print/paddlefish/Makefile $

PORTNAME=	paddlefish
PORTVERSION=	0.9.14
CATEGORIES=	print
MASTER_SITES=	GH

MAINTAINER=	luis.penaranda@gmx.com
COMMENT=	Lightweight C++ library for creating PDF files
WWW=		https://github.com/luis4a0/paddlefish

LICENSE=	GPLv3+
LICENSE_FILE=	${WRKSRC}/LICENSE

USES=		cmake:insource compiler:c++17-lang pkgconfig
USE_GITHUB=	yes
GH_ACCOUNT=	luis4a0
GH_PROJECT=	paddlefish
# No release tag exists for 0.9.13 yet, so pin to the commit that carries the
# version bump plus the merged Debian/RPM packaging. It is content-addressed
# by SHA, hence stable and reproducible.
GH_TAGNAME=	3b84710bc099e6cf909d2f59c8fbfd0900a5816f
# The GitHub tarball does not contain git submodules, so fetch the two vendored
# libraries at their pinned commits (see .gitmodules) and extract them into
# 3rd-party/ where the CMake build expects them. Regenerate distinfo with
# `make makesum` after any change; CI validates the fetch+checksum step.
GH_TUPLE=	nothings/stb:6b5799bae8a1fe3792691ef4b72ae26434c3e799:stb:3rd-party/stb \
		googlefonts/opensans:6cbc400d4855abee59d85c4ed871d510399bce7b:opensans:3rd-party/opensans

USE_LDCONFIG=	yes

# zlib lives in the FreeBSD base system (headers in /usr/include), so no
# LIB_DEPENDS is required for it; only cmake is an extra build dependency.
BUILD_DEPENDS=	cmake:devel/cmake

CMAKE_ON=	BUILD_SHARED_LIBS \
		PADDLEFISH_BUILD_TESTS \
		PADDLEFISH_USE_ZLIB \
		PADDLEFISH_USE_STB_TRUETYPE \
		PADDLEFISH_USE_STB_IMAGE
CMAKE_OFF=	PADDLEFISH_BUILD_EXAMPLES

# Run the test suite (ctest) as part of `make test`.
do-test:
	@cd ${BUILD_WRKSRC} && ${SETENV} ${TEST_ENV} ctest --output-on-failure

# Ship the README and CHANGELOG as documentation.
post-install:
	${MKDIR} ${STAGEDIR}${DOCSDIR}
	${INSTALL_DATA} ${WRKSRC}/README.md ${STAGEDIR}${DOCSDIR}
	${INSTALL_DATA} ${WRKSRC}/CHANGELOG.md ${STAGEDIR}${DOCSDIR}

.include <bsd.port.mk>

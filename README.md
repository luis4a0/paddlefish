# Paddlefish

Paddlefish is a lightweight library to create PDF files. It is
designed to be as simple as possible. The output PDF contains the header,
some global objects, the pages with their local objects and one xref table.
Paddlefish only produces PDF version 1.4.

The architecture is, as said above, as simple as it can be. There are
global objects, encapsulated in the Object class. Currently, a global
object can be a font or a color profile. Non-global objects are objects
local to a given page, such as images and text strings. The basic
difference between global and local objects is when an object number is
assigned to them. For global objects, an object number is assigned when the
object is created. For instance, the function which creates a color space
returns an identifier, which can be used to reference the object later. On
the other hand, a local object only receives an object number when it is
written on the page, that is, only when the final document is produced.

## Quick start

Clone recursively (the STB headers and the Open Sans test font are submodules):

```sh
git clone --recursive https://github.com/luis4a0/paddlefish.git
cmake -S paddlefish -B build -DCMAKE_BUILD_TYPE=Release -DPADDLEFISH_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
cmake --install build --prefix /path/to/prefix
```

Consumers can use the installed CMake package:

```cmake
find_package(paddlefish CONFIG REQUIRED)
target_link_libraries(myapp PRIVATE paddlefish::paddlefish)
```

or pkg-config:

```sh
pkg-config --cflags --libs paddlefish
```

The examples provided in the `examples/` folder can be inspiring to understand
how the library works.

## License

Paddlefish is licensed under the GNU Lesser General Public License v2.1 or
later (see [LICENSE](LICENSE)). You may link it into applications under any
terms, including proprietary ones; if you modify or redistribute Paddlefish
itself, your changes must remain under this license. Bundled third-party
components are described in [THIRD_PARTY_NOTICES](THIRD_PARTY_NOTICES): STB
(MIT/public-domain) and the Open Sans test font (SIL Open Font License 1.1).

## Output file structure

Objects on the output PDF are written in the following order. Object 1 is
the document catalog, 2 contains the document outlines, 3 is the page
dictionary, 4 describes page labels and 5 is the information dictionary.
These five objects are the document header.

From object 6, global objects are written. Then, each page with its objects
is written. Finally, the cross-reference table and the document trailer.

All objects have generation number 0, this means paddlefish generates the
file at once, and it is not capable of editing. Thus, the document contains
only one cross-reference table.

## Zlib

If present, `zlib` implements the flate encoding of some parts of the PDF.
If not, the output will be anyway perfectly valid. To disable the use of
zlib, set `PADDLEFISH_USE_ZLIB` to `OFF` in CMake. This can be useful to see
the uncompressed contents of a produced PDF with any text editor.

## Images

Even paddlefish supporting JPEG encoding, it does not depend on libjpeg.
The JPEG file contents are copied straight into the output PDF.

When `PADDLEFISH_USE_STB_IMAGE` is enabled (ON by default), Paddlefish uses
the vendored [STB Image library](https://github.com/nothings/stb) to read
JPEG intrinsic pixel size and to infer JPEG colorspace when `COLORSPACE_AUTO`
is requested. `COLORSPACE_AUTO` maps JPEG components to device colorspaces
(1 -> `DeviceGray`, 3 -> `DeviceRGB`, 4 -> `DeviceCMYK`). It is available
for both the auto-sized JPEG overloads and the existing explicit-size JPEG
overloads. This keeps the library self-contained and lightweight.

The existing JPEG functions that take explicit pixel dimensions remain
available, including for builds without STB Image. The JPEG helpers reject
non-JPEG files.

STB Image does not expose ICC profiles embedded in JPEG files (APP2 markers).
To use an embedded or external ICC profile, add it with
`add_icc_color_profile()` and pass that colorspace id explicitly.

For examples of using external image libraries such as libjpeg or libpng to
decode image data before passing pixels to Paddlefish, see the
[empdfer](https://github.com/luis4a0/empdfer) code.

Images can also be provided as raw pixel bytes and an optional soft mask.
Using JPEG files as input, a soft mask cannot be specified.

Also supported are 1-bit image masks, commonly known as stencil masks.

## Color spaces

Device RGB and gray, ICC-based, CalGray, CalRGB and indexed color spaces
are currently supported by paddlefish.

## Fonts

The 14 standard Type 1 fonts are supported, as well as TrueType fonts through
the [STB TrueType library](https://github.com/nothings/stb). The latter can be
disabled with the `PADDLEFISH_USE_STB_TRUETYPE` flag in CMake. Only fonts with
`glyf` outlines are embedded; CFF-based OpenType fonts (`OTTO`) and other
PostScript-outline fonts (`typ1`) are rejected.

TrueType glyf subsetting is supported. Pass `SUBSET` as the embed mode to
`add_truetype_font()` / `add_type2_cid_font()` to embed only the glyphs used by
text drawn with that font (including `.notdef` and composite-glyph components).
Character usage is collected from `Page::add_text()` calls; text inserted via
raw PDF commands is not tracked automatically. If no usage was recorded, a
minimal subset is embedded. Use `EMBEDDED_FONT` to embed the full font program
or `NOT_EMBEDDED` to reference it.

Font files are checked for structural consistency before being handed to STB.
This is a best-effort preflight, not a security boundary: STB explicitly does
not guarantee safety when parsing untrusted font files, so do not pass
untrusted fonts to paddlefish.

## Graphics states

We implemented graphics states because it is the only way to specify fill
and stroke opacity. Graphics states are for us global objects.

## Optional content groups (OCG)

Paddlefish implements marked content. This is implemented as described in
the 1.5 version of the standard, although we keep marking PDF as 1.4. This
was done this way because readers only compliant with version 1.4 ignore
the objects of version 1.5.

Objects related to OCG are different to the rest: OCG needs some global
objects as well as local objects. This makes their implementation tricky;
they are declared in the page and, when it is added to the document, OCG
information is transferred, and the object numbers of the OCG's computed.

## Why the is the lib named that way?

I grepped for `p.*d.*f.*` a file with thousand of words and choose
'paddlefish' because I love the river and everything related to it.

## Using, contributing, requesting features

If you find this library useful, I'd be happy to hear about how you use it.
If you think the software can be improved by adding/changing something,
please let me know. I'll appreciate any comment regarding the library.

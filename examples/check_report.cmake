# Runs the report example and checks the generated PDF for the markers
# that make the example interesting: the three embedded Open Sans subsets,
# the axial shading and its interpolation function of the header band, the
# clipping rectangle it is painted in, and the word-level text positioning
# that the justification of the summary paragraph needs.
#
# Usage: cmake -DREPORT_BIN=<path> -DWORK_DIR=<path> -P check_report.cmake

if(NOT DEFINED REPORT_BIN OR NOT DEFINED WORK_DIR)
    message(FATAL_ERROR "REPORT_BIN and WORK_DIR must be defined")
endif()

execute_process(COMMAND "${REPORT_BIN}"
                WORKING_DIRECTORY "${WORK_DIR}"
                RESULT_VARIABLE run_result)
if(NOT run_result EQUAL 0)
    message(FATAL_ERROR "the report example failed with ${run_result}")
endif()

set(pdf "${WORK_DIR}/report.pdf")
if(NOT EXISTS "${pdf}")
    message(FATAL_ERROR "${pdf} was not generated")
endif()

# paddlefish does not compress these content streams, so the operators are
# plain text. file(STRINGS) skips the binary parts of the file. The
# parentheses and the dot are escaped because the patterns are regular
# expressions.
set(markers
    "\\(Quarterly Operations Report\\) Tj"
    "\\(Summary\\) Tj"
    "\\(Online\\) Tj"
    "-OpenSans-Regular"
    "-OpenSans-Bold"
    "-OpenSans-Italic"
    "/ShadingType 2"
    "/FunctionType 2"
    "/sh[0-9]+ sh"
    " re W n$"
    "^/DeviceRGB cs$"
    "^/DeviceRGB CS$"
)
foreach(marker IN LISTS markers)
    file(STRINGS "${pdf}" found REGEX "${marker}")
    if(NOT found)
        message(FATAL_ERROR "marker not found in report.pdf: ${marker}")
    endif()
endforeach()

# One embedded font program and one TrueType font dictionary per face:
# Regular, Bold and Italic.
file(STRINGS "${pdf}" font_files REGEX "FontFile2")
list(LENGTH font_files font_file_count)
if(NOT font_file_count EQUAL 3)
    message(FATAL_ERROR "expected 3 embedded fonts, found ${font_file_count}")
endif()

file(STRINGS "${pdf}" true_types REGEX "/Subtype /TrueType")
list(LENGTH true_types true_type_count)
if(NOT true_type_count EQUAL 3)
    message(FATAL_ERROR "expected 3 TrueType fonts, found ${true_type_count}")
endif()

# Every string of the example is a single line drawn at its own measured
# position, so the number of text positioning operators (Td, one per text
# object) must match the number of show operators (Tj, one per string).
# The summary paragraph is drawn word by word to justify it, which keeps the
# total well above the number of labels of the chart and the headings.
file(STRINGS "${pdf}" shows REGEX " Tj$")
list(LENGTH shows show_count)
file(STRINGS "${pdf}" positions REGEX " Td$")
list(LENGTH positions position_count)
if(NOT show_count EQUAL position_count)
    message(FATAL_ERROR "expected one Td per Tj, found ${position_count} "
                        "positions and ${show_count} shows")
endif()
if(show_count LESS 70)
    message(FATAL_ERROR "expected at least 70 positioned strings, "
                        "found ${show_count}")
endif()

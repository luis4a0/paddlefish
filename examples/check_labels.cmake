# Runs the labels example and checks the generated PDF for the markers
# that make the example interesting: three pages of labels, the batch of
# 20 orders, the dashed separators and the barcode (exactly 49 bars per
# order: 15 symbols of 3 bars plus the 4 bars of the stop pattern).
#
# Usage: cmake -DLABELS_BIN=<path> -DWORK_DIR=<path> -P check_labels.cmake

if(NOT DEFINED LABELS_BIN OR NOT DEFINED WORK_DIR)
    message(FATAL_ERROR "LABELS_BIN and WORK_DIR must be defined")
endif()

execute_process(COMMAND "${LABELS_BIN}"
                WORKING_DIRECTORY "${WORK_DIR}"
                RESULT_VARIABLE run_result)
if(NOT run_result EQUAL 0)
    message(FATAL_ERROR "the labels example failed with ${run_result}")
endif()

set(pdf "${WORK_DIR}/labels.pdf")
if(NOT EXISTS "${pdf}")
    message(FATAL_ERROR "${pdf} was not generated")
endif()

# paddlefish does not compress these content streams, so the operators are
# plain text. file(STRINGS) skips the binary parts of the file. The
# parentheses and the dot are escaped because the patterns are regular
# expressions.
set(markers
    "PAGE 1 / 3"
    "PAGE 2 / 3"
    "PAGE 3 / 3"
    "ORD-2026-0001"
    "ORD-2026-0020"
)
foreach(marker IN LISTS markers)
    file(STRINGS "${pdf}" found REGEX "${marker}")
    if(NOT found)
        message(FATAL_ERROR "marker not found in labels.pdf: ${marker}")
    endif()
endforeach()

# One "SHIP TO" per label: the whole batch of 20 made it into the PDF.
file(STRINGS "${pdf}" ship_tos REGEX "SHIP TO")
list(LENGTH ship_tos ship_to_count)
if(NOT ship_to_count EQUAL 20)
    message(FATAL_ERROR "expected 20 labels, found ${ship_to_count}")
endif()

# One dashed separator per label (the "3 2 d" dash-pattern operator).
file(STRINGS "${pdf}" dashes REGEX "^3 2 d$")
list(LENGTH dashes dash_count)
if(NOT dash_count EQUAL 20)
    message(FATAL_ERROR "expected 20 dashed separators, found ${dash_count}")
endif()

# Barcode bars: lines that end in an "re" operator without a paint
# operator after it. Filled rectangles of the layout end in "re f" and the
# label borders in "re S", so only the barcode bars match. 49 bars per
# order times 20 orders.
file(STRINGS "${pdf}" bars REGEX " re$")
list(LENGTH bars bar_count)
if(NOT bar_count EQUAL 980)
    message(FATAL_ERROR "expected 980 barcode bars, found ${bar_count}")
endif()

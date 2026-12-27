# Runs the invoice example and checks the generated PDF for the markers
# that make the example interesting: the two pages, the COPY watermark
# and the alpha of its graphics state.
#
# Usage: cmake -DINVOICE_BIN=<path> -DWORK_DIR=<path> -P check_invoice.cmake

if(NOT DEFINED INVOICE_BIN OR NOT DEFINED WORK_DIR)
    message(FATAL_ERROR "INVOICE_BIN and WORK_DIR must be defined")
endif()

execute_process(COMMAND "${INVOICE_BIN}"
                WORKING_DIRECTORY "${WORK_DIR}"
                RESULT_VARIABLE run_result)
if(NOT run_result EQUAL 0)
    message(FATAL_ERROR "the invoice example failed with ${run_result}")
endif()

set(pdf "${WORK_DIR}/invoice.pdf")
if(NOT EXISTS "${pdf}")
    message(FATAL_ERROR "${pdf} was not generated")
endif()

# paddlefish does not compress these content streams, so the operators are
# plain text. file(STRINGS) skips the binary parts of the file. The
# parentheses and the dot are escaped because the patterns are regular
# expressions.
set(markers
    "PAGE 1 / 2"
    "PAGE 2 / 2"
    "\\(COPY\\) Tj"
    "/ca 0\\.3"
)
foreach(marker IN LISTS markers)
    file(STRINGS "${pdf}" found REGEX "${marker}")
    if(NOT found)
        message(FATAL_ERROR "marker not found in invoice.pdf: ${marker}")
    endif()
endforeach()

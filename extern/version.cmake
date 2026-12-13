#
# version.cmake - generate SWMM version information header
#
# Created: November 2, 2021
# Updated:
#
# Author:  see CONTRIBUTORS
#
# Usage:
#   GEN_VER_HEADER=ON -- overwrites version.h file with current info 
#


option(GEN_VER_HEADER "Automatically update version header" ON)

if(GEN_VER_HEADER)

    # Get the latest commit hash for the working branch
    execute_process(
        COMMAND 
            git rev-parse HEAD
        WORKING_DIRECTORY 
            ${CMAKE_CURRENT_LIST_DIR}
        OUTPUT_VARIABLE 
            GIT_HASH
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )

    # Generate a build id
    string(
        TIMESTAMP BUILD_ID UTC
    )

    # Configure the version header
    configure_file(
        ../../extern/version.h.in version.h
    )

    # A copy left in the source tree would shadow the generated header.
    file(REMOVE ${CMAKE_CURRENT_SOURCE_DIR}/version.h)
    if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/version.h)
        message(FATAL_ERROR "Cannot remove ${CMAKE_CURRENT_SOURCE_DIR}/version.h")
    endif()

endif()

# Names the package after the commit the program was built from.  cpack runs
# this each time (CPACK_PROJECT_CONFIG_FILE), so the name follows the
# generated header and not the last configure.  CMakeLists.txt sets
# CPACK_TSW_COMMIT_HEADER and, with @COMMIT@ for the hash, CPACK_TSW_FILE_NAME.
if(NOT EXISTS "${CPACK_TSW_COMMIT_HEADER}")
    message(FATAL_ERROR "no ${CPACK_TSW_COMMIT_HEADER}: build before packaging")
endif()
file(STRINGS "${CPACK_TSW_COMMIT_HEADER}" line REGEX "^#define TSW_COMMIT ")
string(REGEX REPLACE ".*\"(.*)\".*" "\\1" commit "${line}")
string(REPLACE "@COMMIT@" "${commit}" CPACK_PACKAGE_FILE_NAME
    "${CPACK_TSW_FILE_NAME}")
set(CPACK_PACKAGE_VERSION "${commit}")

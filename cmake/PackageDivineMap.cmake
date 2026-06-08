if(NOT DEFINED DIVINEMAP_STAGE_DIR)
    message(FATAL_ERROR "DIVINEMAP_STAGE_DIR is required.")
endif()
if(NOT DEFINED DIVINEMAP_OUTPUT_DIR)
    message(FATAL_ERROR "DIVINEMAP_OUTPUT_DIR is required.")
endif()
if(NOT DEFINED DIVINEMAP_SOURCE_EXE)
    message(FATAL_ERROR "DIVINEMAP_SOURCE_EXE is required.")
endif()
if(NOT DEFINED DIVINEMAP_WINDEPLOYQT)
    message(FATAL_ERROR "DIVINEMAP_WINDEPLOYQT is required.")
endif()
if(NOT DEFINED DIVINEMAP_MAKENSIS)
    message(FATAL_ERROR "DIVINEMAP_MAKENSIS is required.")
endif()
if(NOT DEFINED DIVINEMAP_NSIS_SCRIPT)
    message(FATAL_ERROR "DIVINEMAP_NSIS_SCRIPT is required.")
endif()
if(NOT DEFINED DIVINEMAP_VERSION)
    set(DIVINEMAP_VERSION "0.1.0")
endif()

if(NOT EXISTS "${DIVINEMAP_SOURCE_EXE}")
    message(FATAL_ERROR "DivineMap executable not found: ${DIVINEMAP_SOURCE_EXE}")
endif()
if(NOT EXISTS "${DIVINEMAP_WINDEPLOYQT}")
    message(FATAL_ERROR "windeployqt not found: ${DIVINEMAP_WINDEPLOYQT}")
endif()
if(NOT EXISTS "${DIVINEMAP_MAKENSIS}")
    message(FATAL_ERROR "makensis not found: ${DIVINEMAP_MAKENSIS}")
endif()
if(NOT EXISTS "${DIVINEMAP_NSIS_SCRIPT}")
    message(FATAL_ERROR "NSIS script not found: ${DIVINEMAP_NSIS_SCRIPT}")
endif()

file(REMOVE_RECURSE "${DIVINEMAP_STAGE_DIR}")
file(MAKE_DIRECTORY "${DIVINEMAP_STAGE_DIR}")
file(MAKE_DIRECTORY "${DIVINEMAP_OUTPUT_DIR}")

set(staged_exe "${DIVINEMAP_STAGE_DIR}/DivineMap.exe")
file(COPY "${DIVINEMAP_SOURCE_EXE}" DESTINATION "${DIVINEMAP_STAGE_DIR}")

execute_process(
    COMMAND "${DIVINEMAP_WINDEPLOYQT}" --release --webengine --dir "${DIVINEMAP_STAGE_DIR}" "${staged_exe}"
    RESULT_VARIABLE windeployqt_result
)
if(NOT windeployqt_result EQUAL 0)
    message(FATAL_ERROR "windeployqt failed with exit code ${windeployqt_result}.")
endif()

execute_process(
    COMMAND "${DIVINEMAP_MAKENSIS}"
        "/DAPP_VERSION=${DIVINEMAP_VERSION}"
        "/DSTAGE_DIR=${DIVINEMAP_STAGE_DIR}"
        "/DOUTPUT_DIR=${DIVINEMAP_OUTPUT_DIR}"
        "${DIVINEMAP_NSIS_SCRIPT}"
    RESULT_VARIABLE makensis_result
)
if(NOT makensis_result EQUAL 0)
    message(FATAL_ERROR "makensis failed with exit code ${makensis_result}.")
endif()

set(installer_path "${DIVINEMAP_OUTPUT_DIR}/DivineMap-${DIVINEMAP_VERSION}-Setup.exe")
if(NOT EXISTS "${installer_path}")
    message(FATAL_ERROR "Expected installer was not generated: ${installer_path}")
endif()

message(STATUS "Generated installer: ${installer_path}")

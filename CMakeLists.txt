cmake_minimum_required(VERSION 3.21)
project(WPKG LANGUAGES NONE)

if(NOT CMAKE_HOST_WIN32 OR NOT CMAKE_GENERATOR MATCHES "^Visual Studio")
    message(FATAL_ERROR "WPKG requires a Windows Visual Studio generator with MSVC and MFC.")
endif()

enable_language(CXX RC)
if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "MSVC" OR MSVC_VERSION LESS 1910)
    message(FATAL_ERROR "Use MSVC v141 (Visual Studio 2017) or newer.")
endif()
if(NOT CMAKE_VS_PLATFORM_NAME MATCHES "^(Win32|x64)$")
    message(FATAL_ERROR "Choose -A Win32 or -A x64.")
endif()

# Match the legacy projects: static MFC, static CRT, and narrow CString.
set(CMAKE_MFC_FLAG 1)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(TO_CMAKE_PATH "$ENV{SystemRoot}/System32" windows_system_dir)
if(NOT EXISTS "${windows_system_dir}/msxml6.dll")
    message(FATAL_ERROR "The Windows system copy of msxml6.dll is required for #import.")
endif()

set(components "${CMAKE_CURRENT_SOURCE_DIR}/Sources/Components")
set(settings_sources
    ${components}/ExceptionEx.cpp
    ${components}/Secret.cpp
    ${components}/Settings.cpp
    ${components}/XmlSettings.cpp
)

function(wpkg_target target source_dir)
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/${source_dir}")
    target_compile_definitions(${target} PRIVATE
        WIN32 _MBCS WINVER=0x0601 _WIN32_WINNT=0x0601
    )
    target_include_directories(${target} PRIVATE
        "$<$<COMPILE_LANGUAGE:CXX>:${windows_system_dir}>"
    )
    target_link_libraries(${target} PRIVATE
        advapi32 gdiplus mpr ole32 oleaut32 uuid ws2_32
        debug comsuppwd optimized comsuppw
    )
endfunction()

add_executable(wpkginst WIN32
    Sources/wpkginst/BasePropertyPage.cpp
    Sources/wpkginst/editEx.cpp
    Sources/wpkginst/listctrlEx.cpp
    Sources/wpkginst/PrioritySettings.cpp
    Sources/wpkginst/SrvCtrlResultDlg.cpp
    Sources/wpkginst/stdafx.cpp
    Sources/wpkginst/TabCtrlEx.cpp
    Sources/wpkginst/TabGeneral.cpp
    Sources/wpkginst/TabLaptopMode.cpp
    Sources/wpkginst/TabLogonSettings.cpp
    Sources/wpkginst/TabMain.cpp
    Sources/wpkginst/TestSettings.cpp
    Sources/wpkginst/ToolsPage.cpp
    Sources/wpkginst/wpkginst.cpp
    Sources/wpkginst/wpkginstDlg.cpp
    Sources/wpkginst/wpkginst.rc
    ${components}/AppTool.cpp
    ${components}/EventHandler.cpp
    ${components}/NetConnection.cpp
    ${components}/Parameters.cpp
    ${components}/RunProcess.cpp
    ${components}/SecureFile.cpp
    ${components}/Security.cpp
    ${components}/ServerPing.cpp
    ${components}/ServiceControl.cpp
    ${settings_sources}
)
wpkg_target(wpkginst Sources/wpkginst)
target_compile_definitions(wpkginst PRIVATE _WINDOWS)
set_target_properties(wpkginst PROPERTIES OUTPUT_NAME WPKGInst)

add_executable(WPKGSrv
    Sources/MainService/main.cpp
    Sources/MainService/service.cpp
    Sources/MainService/StdAfx.cpp
    Sources/MainService/WPKGSrv.rc
    ${components}/EventHandler.cpp
    ${components}/EventLog.cpp
    ${components}/FileMap.cpp
    ${components}/NetConnection.cpp
    ${components}/ProgressMessage.cpp
    ${components}/Report.cpp
    ${components}/RunProcess.cpp
    ${components}/Security.cpp
    ${components}/ServerPing.cpp
    ${components}/WpkgWorker.cpp
    ${settings_sources}
)
wpkg_target(WPKGSrv Sources/MainService)
target_compile_definitions(WPKGSrv PRIVATE _CONSOLE)
target_link_libraries(WPKGSrv PRIVATE version wtsapi32)

add_executable(WPKGMessage WIN32
    Sources/WPKGMessage/InterruptDlg.cpp
    Sources/WPKGMessage/stdafx.cpp
    Sources/WPKGMessage/WPKGMessage.cpp
    Sources/WPKGMessage/WPKGMessageDlg.cpp
    Sources/WPKGMessage/WPKGMessage.rc
    ${components}/AppTool.cpp
    ${components}/EventHandler.cpp
    ${components}/FileMap.cpp
    ${components}/Report.cpp
    ${components}/RunProcess.cpp
    ${components}/ServiceControl.cpp
    ${settings_sources}
)
wpkg_target(WPKGMessage Sources/WPKGMessage)
target_compile_definitions(WPKGMessage PRIVATE _WINDOWS)

add_library(wpkglogon SHARED
    Sources/wpkglogon/stdafx.cpp
    Sources/wpkglogon/wpkglogon.cpp
    Sources/wpkglogon/wpkglogon.def
    Sources/wpkglogon/wpkglogon.rc
    ${settings_sources}
)
wpkg_target(wpkglogon Sources/wpkglogon)
target_compile_definitions(wpkglogon PRIVATE _WINDOWS _USRDLL)

include(CTest)
if(BUILD_TESTING)
    add_executable(wpkg_settings_test
        tests/settings_test.cpp
        ${components}/Parameters.cpp
        ${settings_sources}
    )
    wpkg_target(wpkg_settings_test Sources/wpkginst)
    target_compile_definitions(wpkg_settings_test PRIVATE _CONSOLE)
    add_test(NAME wpkg.settings COMMAND wpkg_settings_test
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/settings.xml")
    set_tests_properties(wpkg.settings PROPERTIES TIMEOUT 20)

    option(WPKG_TEST_UNCONFIGURED "Check that an unconfigured Windows runner needs no WPKG registry path" OFF)
    if(WPKG_TEST_UNCONFIGURED)
        add_test(NAME wpkg.unconfigured COMMAND wpkg_settings_test --unconfigured)
        set_tests_properties(wpkg.unconfigured PROPERTIES TIMEOUT 20)
    endif()
endif()

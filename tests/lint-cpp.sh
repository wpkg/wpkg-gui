#!/bin/sh
set -eu

# MFC headers and the MSXML type library are checked by the Windows build.
for platform in win32A win64; do
    "${CPPCHECK:-cppcheck}" --enable=warning,performance,portability \
        --library=windows --std=c++14 --platform="$platform" \
        --error-exitcode=1 --template=gcc \
        -D_WIN32 -D_MSC_VER=1930 -D_MBCS -ISources/wpkginst \
        Sources/Components/Parameters.cpp \
        Sources/Components/Settings.cpp \
        Sources/Components/XmlSettings.cpp \
        tests/settings_test.cpp
done

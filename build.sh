#!/usr/bin/env bash

# trike build script for Linux and MacOS
# run from project directory

# create build directories if needed
mkdir -p build/debug
mkdir -p build/release
mkdir -p build/web

# build debug
cd build/debug
cmake -DCMAKE_BUILD_TYPE=Debug ../..
cmake --build . --config Debug

# build release only if debug build was successful
if [ $? -eq 0 ]; then
cd ../release
cmake -DCMAKE_BUILD_TYPE=Release ../..
cmake --build . --config Release
fi

# build web
# this will only work if the emscripten SDK has been pulled
# and its activation scripts have been run, setting up required environment variables
# go to https://emscripten.org/docs/getting_started/downloads.html for details

# disable for now
#if [ $? -eq 0 ]; then
#cd ../web
#emcmake cmake -DCMAKE_BUILD_TYPE=Release ../..
#emmake make -j4
#fi

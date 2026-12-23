#!/bin/bash
# Build Colin for the browser from the files in this folder and put it on
# GitHub Pages, where everybody can open it.
#
# Needs Qt for WebAssembly, the desktop Qt of the same version, the Emscripten
# version that belongs to it (5.0.5 for Qt 6.12.1) and a checkout of the branch
# gh-pages in ~/colin-pages.

set -e

source=$(dirname "$(realpath "$0")")
qt=~/Qt/6.12.1
build=~/colin-build-wasm
pages=~/colin-pages

source ~/emsdk/emsdk_env.sh
sh $qt/wasm_singlethread/bin/qt-cmake -S "$source" -B $build -G Ninja \
    -DQT_HOST_PATH=$qt/gcc_64 -DBUILD_TESTING=OFF
cmake --build $build

version=$(git -C "$source" describe --always --dirty)
cd $pages
cp $build/{index.html,qtloader.js,Colin.js,Colin.wasm} .
git add .
git diff --cached --quiet || git commit -m "Colin for the browser, built from $version"
git push

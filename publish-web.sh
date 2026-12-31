#!/bin/bash
# Build Colin and Colin-cs for the browser from the files in this folder and put
# them on GitHub Pages, where everybody can open them. Colin is the start page,
# Colin-cs is Colin-cs.html.
#
# Needs Qt for WebAssembly and the desktop Qt of the same version, both with the
# add-on Canvas Painter, the Emscripten version that belongs to it (5.0.5 for Qt
# 6.12.1) and a checkout of the branch gh-pages in ~/colin-pages.

set -e

source=$(dirname "$(realpath "$0")")
qt=~/Qt/6.12.1
build=~/colin-build-wasm
pages=~/colin-pages

if [ "$(git -C "$source" branch --show-current)" != main ]; then
    echo "Only the branch main is published." >&2
    exit 1
fi

source ~/emsdk/emsdk_env.sh
sh $qt/wasm_singlethread/bin/qt-cmake -S "$source" -B $build -G Ninja \
    -DQT_HOST_PATH=$qt/gcc_64 -DBUILD_TESTING=OFF
cmake --build $build

version=$(git -C "$source" describe --always --dirty)
cd $pages
cp $build/{qtloader.js,Colin.js,Colin.wasm,Colin-cs.html,Colin-cs.js,Colin-cs.wasm} .
cp $build/Colin.html index.html
git add .
git diff --cached --quiet || git commit -m "Colin and Colin-cs for the browser, built from $version"
git push

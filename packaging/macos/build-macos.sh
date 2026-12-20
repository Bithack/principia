#!/bin/bash
set -eu

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
PREFIX="${ROOT}/build-macos-deps"
WORK="${ROOT}/build-macos-deps-src"

COMMON_CMAKE_ARGS=(
    -G Ninja
    "-DCMAKE_OSX_DEPLOYMENT_TARGET=11.0"
    -DCMAKE_BUILD_TYPE=Release
)

build_dep() {
    local arch="$1"
    local prefix="$2"
    local name="$3"
    local repo="$4"
    local tag="$5"
    shift 5

    local src="${WORK}/${name}"
    local build="${src}/build-${arch}"

    echo "===== ${name} (${arch}) ====="

    if [ -d "$src" ]; then
        pushd "$src"
        git fetch --depth 1 origin "$tag"
        git reset --hard FETCH_HEAD
        popd
    else
        git clone --depth 1 --branch "$tag" "$repo" "$src"
    fi

    cmake -S "$src" -B "$build" \
        "${COMMON_CMAKE_ARGS[@]}" \
        "-DCMAKE_OSX_ARCHITECTURES=${arch}" \
        "-DCMAKE_INSTALL_PREFIX=${prefix}" \
        "$@"

    cmake --build "$build" --parallel
    cmake --install "$build"
}

build_deps() {
    local arch="$1"
    local prefix="${PREFIX}/${arch}"

    mkdir -p "$prefix"

    build_dep \
        "$arch" "$prefix" \
        zlib \
        https://github.com/madler/zlib.git \
        v1.4 \
        -DZLIB_BUILD_{SHARED,TESTING}=OFF

    build_dep \
        "$arch" "$prefix" \
        curl \
        https://github.com/curl/curl.git \
        curl-8_14_1 \
        -DCMAKE_PREFIX_PATH="$prefix" \
        -DBUILD_SHARED_LIBS=OFF -DBUILD_STATIC_LIBS=ON \
        -DBUILD_{CURL_EXE,EXAMPLES,LIBCURL_DOCS,MISC_DOCS}=OFF \
        -DCURL_DISABLE_{ALTSVC,AWS,BASIC_AUTH,BEARER_AUTH,BINDLOCAL,DICT,DIGEST_AUTH,DOH,FTP,GOPHER,HSTS,IMAP,IPFS,KERBEROS_AUTH,LDAP,LDAPS,MQTT,NEGOTIATE_AUTH,PARSEDATE,POP3,RTSP,SMB,SMTP,SOCKETPAIR,SRP,TELNET,TFTP,WEBSOCKETS}=ON \
        -DCURL_USE_{LIBPSL,LIBSSH2}=OFF \
        -DCURL_USE_SECTRANSP=ON \
        -DUSE_{LIBIDN2,NGHTTP2}=OFF \
        -DCURL_ZLIB=ON -DCURL_{BROTLI,ZSTD}=OFF

    build_dep \
        "$arch" "$prefix" \
        libpng \
        https://github.com/pnggroup/libpng.git \
        v1.6.58 \
        -DCMAKE_PREFIX_PATH="$prefix" \
        -DPNG_STATIC=ON -DPNG_{SHARED,TESTS,TOOLS}=OFF \

    build_dep \
        "$arch" "$prefix" \
        libjpeg-turbo \
        https://github.com/libjpeg-turbo/libjpeg-turbo.git \
        3.2.0 \
        -DENABLE_SHARED=OFF -DENABLE_STATIC=ON \
        -DWITH_{TURBOJPEG,TOOLS,TESTS}=OFF

    build_dep \
        "$arch" "$prefix" \
        freetype \
        https://github.com/freetype/freetype.git \
        VER-2-14-3 \
        -DFT_DISABLE_{BZIP2,BROTLI,HARFBUZZ,PNG}=ON
}

merge_library() {
    local name="$1"
    echo "Merging ${name}"

    lipo -create "${PREFIX}/arm64/lib/${name}" "${PREFIX}/x86_64/lib/${name}" \
        -output "${PREFIX}/universal/lib/${name}"
}

merge_deps() {
    local universal="${PREFIX}/universal"
    mkdir -p "$universal/lib"

    cp -a "${PREFIX}/arm64/include" "$universal/"

    merge_library libcurl.a
    merge_library libpng16.a
    merge_library libjpeg.a
    merge_library libfreetype.a
    merge_library libz.a
}

build_principia() {
    pushd "$ROOT"

    local LIB="${PREFIX}/universal/lib"
    local INCLUDE="${PREFIX}/universal/include"

    echo "Building Principia..."

    mkdir -p build-macos; cd build-macos
    cmake .. \
        "${COMMON_CMAKE_ARGS[@]}" \
        "-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64" \
        "-DCMAKE_PREFIX_PATH=${PREFIX}/universal" \
        -DUSE_VENDORED_SDL3=ON \
        -DUNITY_BUILD=ON \
        -DCMAKE_INSTALL_PREFIX=../build/macos/ \
        -DCMAKE_EXE_LINKER_FLAGS="-framework Security -framework SystemConfiguration" \
        -DCURL_INCLUDE_DIR="$INCLUDE" \
        -DCURL_LIBRARY="$LIB/libcurl.a" \
        -DFREETYPE_INCLUDE_DIR_freetype2="$INCLUDE/freetype2" \
        -DFREETYPE_INCLUDE_DIRS="$INCLUDE/freetype2" \
        -DFREETYPE_LIBRARY="$LIB/libfreetype.a" \
        -DJPEG_INCLUDE_DIR="$INCLUDE" \
        -DJPEG_LIBRARY_RELEASE="$LIB/libjpeg.a" \
        -DPNG_PNG_INCLUDE_DIR="$INCLUDE" \
        -DPNG_LIBRARY_RELEASE="$LIB/libpng16.a" \
        -DZLIB_INCLUDE_DIR="$INCLUDE" \
        -DZLIB_LIBRARY_RELEASE="$LIB/libz.a"
    ninja

    ninja package

    popd
}

rm -rf "${PREFIX}"
mkdir -p "${PREFIX}" "${WORK}"

build_deps x86_64
build_deps arm64
merge_deps
build_principia

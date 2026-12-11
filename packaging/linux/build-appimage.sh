#!/bin/sh
set -eu

ARCH="$(uname -m)"
VERSION="${VERSION:-2.0.0}"

pacman_retry() {
    n=0
    while ! pacman "$@"; do
        n=$((n + 1))
        [ "$n" -lt 3 ] || return 1
        sleep 5
    done
}

echo "=== Installing build & Qt6 dependencies ($ARCH) ==="
pacman_retry -Syu --needed --noconfirm \
    cmake \
    ninja \
    qt6-base \
    qt6-charts \
    qt6-wayland \
    sqlite \
    gsl \
    ca-certificates

echo "=== Configuring, building, testing & installing DSEv2 ($VERSION) ==="
rm -rf build dist AppDir
cmake -S . -B build -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr \
    -DDSEV2_DEPLOY_QT_RUNTIME=OFF
cmake --build build --parallel
ctest --test-dir build --output-on-failure
cmake --install build --prefix /usr

echo "=== Installing debloated runtime packages ==="
get-debloated-pkgs --add-common --prefer-nano

export ARCH VERSION
export OUTPATH=./dist
export OUTNAME="DSEv2-${VERSION}-anylinux-${ARCH}.AppImage"
export ICON=/usr/share/icons/hicolor/256x256/apps/bd.dsev2.app.png
export DESKTOP=/usr/share/applications/bd.dsev2.app.desktop
export MAIN_BIN=DSEv2
export DEPLOY_QT=1

if [ -n "${GITHUB_REPOSITORY:-}" ]; then
    export ADD_HOOKS="self-updater.hook"
    export UPINFO="gh-releases-zsync|${GITHUB_REPOSITORY%/*}|${GITHUB_REPOSITORY#*/}|latest|*anylinux-${ARCH}.AppImage.zsync"
fi

echo "=== Bundling with quick-sharun ==="
quick-sharun /usr/bin/DSEv2

echo "=== Creating AnyLinux AppImage ==="
quick-sharun --make-appimage

echo "=== Testing AppImage ==="
quick-sharun --test ./dist/*.AppImage
rm -rf _test-app

ls -lh ./dist

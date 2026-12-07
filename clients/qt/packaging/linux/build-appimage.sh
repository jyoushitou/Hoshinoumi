#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="${ROOT}/build-linux"
APPDIR="${ROOT}/build-linux/AppDir"
cmake -S "${ROOT}" -B "${BUILD}" -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build "${BUILD}"
rm -rf "${APPDIR}"
DESTDIR="${APPDIR}" cmake --install "${BUILD}" --prefix /usr
install -Dm644 "${ROOT}/qml/assets/hoshinoumi.png" "${APPDIR}/usr/share/icons/hicolor/256x256/apps/hoshinoumi.png"
install -Dm644 "${ROOT}/packaging/linux/hoshinoumi-qt.desktop" "${APPDIR}/usr/share/applications/hoshinoumi-qt.desktop"
cp "${ROOT}/packaging/linux/AppRun" "${APPDIR}/AppRun"
chmod +x "${APPDIR}/AppRun"
if ! command -v appimagetool >/dev/null 2>&1; then
  echo "appimagetool 未安装；下载后放到 PATH，或设置 APPIMAGETOOL 环境变量" >&2
  exit 1
fi
"${APPIMAGETOOL:-appimagetool}" "${APPDIR}" "${ROOT}/build-linux/Hoshinoumi-x86_64.AppImage"

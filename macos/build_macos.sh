#!/usr/bin/env bash
# Gera dist/Kon-Kon-Kitsune-macos.zip (KonKonKitsune.app universal: Apple Silicon + Intel). Rode em um Mac.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
W="$ROOT/build-mac"; VERSION="${VERSION:-1.1}"; BUILD="${BUILD:-1}"
SDLV=2.30.9
rm -rf "$W"; mkdir -p "$W" "$ROOT/dist"; cd "$W"
curl -fsSL -o sdl.tgz "https://github.com/libsdl-org/SDL/releases/download/release-$SDLV/SDL2-$SDLV.tar.gz"
tar xzf sdl.tgz
cmake -S "SDL2-$SDLV" -B sdlb -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=10.13 -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST=OFF -DCMAKE_INSTALL_PREFIX="$W/sdl"
cmake --build sdlb -j4
cmake --install sdlb

APP="$W/KonKonKitsune.app"; mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources"
clang -O2 -arch arm64 -arch x86_64 -mmacosx-version-min=10.13 -I"$W/sdl/include/SDL2" -D_THREAD_SAFE \
  -o "$APP/Contents/MacOS/KonKonKitsune" "$ROOT/main_sdl.c" "$ROOT/kitsune_core.c" -I"$ROOT" \
  $("$W/sdl/bin/sdl2-config" --static-libs) -lm
sed "s|@VERSION@|$VERSION|; s|@BUILD@|$BUILD|" "$ROOT/macos/Info.plist" > "$APP/Contents/Info.plist"

# icone (.icns) a partir do icone do PS4
IS="$W/AppIcon.iconset"; mkdir -p "$IS"
for s in 16 32 64 128 256 512; do
  sips -z $s $s "$ROOT/sce_sys/icon0.png" --out "$IS/icon_${s}x${s}.png" >/dev/null
done
cp "$IS/icon_32x32.png" "$IS/icon_16x16@2x.png"; cp "$IS/icon_64x64.png" "$IS/icon_32x32@2x.png"
cp "$IS/icon_256x256.png" "$IS/icon_128x128@2x.png"; cp "$IS/icon_512x512.png" "$IS/icon_256x256@2x.png"
rm "$IS/icon_64x64.png"
iconutil -c icns "$IS" -o "$APP/Contents/Resources/AppIcon.icns" || echo "(sem icone)"
codesign --force --deep -s - "$APP" || true      # assinatura "ad hoc": sem conta Apple, o Mac avisa mas deixa abrir
cp "$ROOT/README.md" "$W/"
ditto -c -k --keepParent "$APP" "$ROOT/dist/Kon-Kon-Kitsune-macos.zip"
echo "pronto: dist/Kon-Kon-Kitsune-macos.zip"

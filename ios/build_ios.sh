#!/usr/bin/env bash
# Gera dist/Kon-Kon-Kitsune-ios.ipa (SEM assinatura; instale com AltStore ou Sideloadly). iOS 12.0 ou mais novo, arm64.
# Rode em um Mac com Xcode. iPhone 5s ate X e iPads com A7 ou mais novos.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
W="$ROOT/build-ios"; VERSION="${VERSION:-1.1}"; BUILD="${BUILD:-1}"
SDLV=2.30.9
rm -rf "$W"; mkdir -p "$W" "$ROOT/dist"; cd "$W"
curl -fsSL -o sdl.tgz "https://github.com/libsdl-org/SDL/releases/download/release-$SDLV/SDL2-$SDLV.tar.gz"
tar xzf sdl.tgz
cmake -S "SDL2-$SDLV" -B sdlb -DCMAKE_BUILD_TYPE=Release -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT=iphoneos \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY \
  -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST=OFF -DCMAKE_INSTALL_PREFIX="$W/sdl"
cmake --build sdlb -j4
cmake --install sdlb

SDK="$(xcrun --sdk iphoneos --show-sdk-path)"
APP="$W/Payload/KonKonKitsune.app"; mkdir -p "$APP"
xcrun --sdk iphoneos clang -O2 -arch arm64 -miphoneos-version-min=12.0 -isysroot "$SDK" -ObjC \
  -I"$W/sdl/include/SDL2" -I"$ROOT" -o "$APP/KonKonKitsune" "$ROOT/main_sdl.c" "$ROOT/kitsune_core.c" \
  "$W/sdl/lib/libSDL2main.a" "$W/sdl/lib/libSDL2.a" \
  -framework AudioToolbox -framework AVFoundation -framework CoreAudio -framework CoreBluetooth -framework CoreFoundation \
  -framework CoreGraphics -framework CoreMotion -framework Foundation -framework GameController -framework ImageIO \
  -framework Metal -framework MobileCoreServices -framework OpenGLES -framework QuartzCore -framework UIKit \
  -weak_framework CoreHaptics -lm
sed "s|@VERSION@|$VERSION|; s|@BUILD@|$BUILD|" "$ROOT/ios/Info.plist" > "$APP/Info.plist"
printf 'APPL????' > "$APP/PkgInfo"

# icones
for s in 120:AppIcon60x60@2x 180:AppIcon60x60@3x 152:AppIcon76x76@2x 76:AppIcon76x76 167:AppIcon83.5x83.5@2x; do
  sips -z "${s%%:*}" "${s%%:*}" "$ROOT/sce_sys/icon0.png" --out "$APP/${s##*:}.png" >/dev/null
done
# tela de abertura (sem ela o iOS roda o app em modo reduzido)
xcrun ibtool --errors --warnings --notices --output-format human-readable-text \
  --compile "$APP/LaunchScreen.storyboardc" "$ROOT/ios/LaunchScreen.storyboard" \
  --minimum-deployment-target 12.0 --platform iphoneos --target-device iphone --target-device ipad \
  || echo "(aviso: ibtool falhou; o app abre, mas pode ficar com borda)"

( cd "$W" && zip -qr "$ROOT/dist/Kon-Kon-Kitsune-ios.ipa" Payload )
echo "pronto: dist/Kon-Kon-Kitsune-ios.ipa"

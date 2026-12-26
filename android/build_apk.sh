#!/usr/bin/env bash
# Monta o projeto Android (baseado no modelo oficial do SDL2) e gera o APK.
# Precisa de: git, JDK 17, Android SDK + NDK (ANDROID_HOME). No GitHub Actions já vem tudo.
#   ./android/build_apk.sh            -> dist/Kon-Kon-Kitsune-android.apk
set -euo pipefail

SDL_TAG="${SDL_TAG:-release-2.30.x}"
VERSION="${VERSION:-1.0}"
VCODE="${VCODE:-1}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="$ROOT/build/android"
PROJ="$OUT/proj"

rm -rf "$OUT"; mkdir -p "$OUT" "$ROOT/dist"
git clone --depth 1 --branch "$SDL_TAG" https://github.com/libsdl-org/SDL "$OUT/SDL"
cp -r "$OUT/SDL/android-project" "$PROJ"
ln -s ../../../SDL "$PROJ/app/jni/SDL"        # (pasta do projeto)/app/jni/SDL -> build/android/SDL

# nossos fontes
SRC="$PROJ/app/jni/src"
rm -f "$SRC"/*
cp "$ROOT"/main_sdl.c "$ROOT"/kitsune_core.c "$ROOT"/kitsune_core_2.inc "$ROOT"/kitsune_text.inc "$ROOT"/kitsune_core.h "$ROOT"/body_sprites.h "$SRC/"
cp "$ROOT/android/Android.mk" "$SRC/Android.mk"

# nome, ícone, orientação
sed -i 's|<string name="app_name">.*</string>|<string name="app_name">Kon-Kon Kitsune</string>|' "$PROJ/app/src/main/res/values/strings.xml"
for d in mdpi hdpi xhdpi xxhdpi xxxhdpi; do
  cp "$ROOT/android/res/mipmap-$d/ic_launcher.png" "$PROJ/app/src/main/res/mipmap-$d/ic_launcher.png"
done
sed -i 's|<activity android:name="SDLActivity"|<activity android:name="SDLActivity" android:screenOrientation="sensorLandscape"|' \
  "$PROJ/app/src/main/AndroidManifest.xml"

# gradle: id do app, versão, só celulares ARM
G="$PROJ/app/build.gradle"
sed -i "s|defaultConfig {|defaultConfig {\n        applicationId \"com.mrkitsune9.konkonkitsune\"|" "$G"
sed -i "s|versionCode 1|versionCode $VCODE|; s|versionName \"1.0\"|versionName \"$VERSION\"|" "$G"
sed -i "s|abiFilters 'armeabi-v7a', 'arm64-v8a', 'x86', 'x86_64'|abiFilters 'armeabi-v7a', 'arm64-v8a'|" "$G"
sed -i "s|APP_PLATFORM=android-19|APP_PLATFORM=android-21|; s|minSdkVersion 19|minSdkVersion 21|" "$G"
if [ -n "${ANDROID_NDK_LATEST_HOME:-}" ]; then
  sed -i "s|compileSdkVersion 34|compileSdkVersion 34\n    ndkPath \"$ANDROID_NDK_LATEST_HOME\"|" "$G"
fi
sed -i 's|APP_ABI := .*|APP_ABI := armeabi-v7a arm64-v8a|' "$PROJ/app/jni/Application.mk"

[ -n "${SKIP_GRADLE:-}" ] && { echo "(sem gradle: só montou o projeto em $PROJ)"; exit 0; }
( cd "$PROJ" && chmod +x gradlew && ./gradlew --no-daemon assembleDebug )
cp "$PROJ/app/build/outputs/apk/debug/app-debug.apk" "$ROOT/dist/Kon-Kon-Kitsune-android.apk"
echo "APK pronto: dist/Kon-Kon-Kitsune-android.apk"

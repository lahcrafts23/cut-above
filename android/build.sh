#!/bin/bash
# Builds Cut-Above.apk. Needs: apt install aapt apksigner zipalign dalvik-exchange, and a JDK.
# usage: KEY=/path/cut-above.p12 KEYPASS=... android/build.sh <versionCode> <versionName> <out.apk>
# Every update must use the same key and a higher versionCode, or phones refuse to install it. Never commit the key.
set -euo pipefail
cd "$(dirname "$0")/.."; CODE=$1 NAME=$2 OUT=$3 W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
export ANDROID_JAR=${ANDROID_JAR:-$HOME/.cache/android-all-14.jar}
[ -f "$ANDROID_JAR" ] || { mkdir -p "$(dirname "$ANDROID_JAR")"; curl -fL -o "$ANDROID_JAR" https://repo1.maven.org/maven2/org/robolectric/android-all/14-robolectric-10818077/android-all-14-robolectric-10818077.jar; }
python3 tools/build.py
mkdir -p "$W/a/www" "$W/c" "$W/d"; cp -r index.html css js data img vendor icons pack-deer.json update.json "$W/a/www/"
cp -r android/res "$W/res"; cp icons/192.png "$W/res/mipmap-xxxhdpi/icon.png"
python3 - "$W" <<'P'
import sys;from PIL import Image
i=Image.new('RGBA',(432,432),(0,0,0,0));b=Image.open('img/skin.webp').convert('RGBA').crop((760,0,1130,370)).resize((290,290),Image.LANCZOS);i.alpha_composite(b,(71,71));i.save(sys.argv[1]+'/res/mipmap-xxxhdpi/front.png')
P
aapt2 compile --dir "$W/res" -o "$W/res.zip"
aapt2 link -I "$ANDROID_JAR" --manifest android/AndroidManifest.xml -A "$W/a" -0 webp -0 png -0 woff2 --min-sdk-version 29 --target-sdk-version 34 --version-code "$CODE" --version-name "$NAME" -o "$W/u.apk" "$W/res.zip"
javac -nowarn --release 8 -classpath "$ANDROID_JAR" -d "$W/c" android/src/nz/cutabove/app/*.java
dalvik-exchange --dex --min-sdk-version=26 --output="$W/d/classes.dex" "$W/c"
(cd "$W/d" && zip -q "$W/u.apk" classes.dex); zipalign -f 4 "$W/u.apk" "$W/z.apk"
apksigner sign --ks "$KEY" --ks-type PKCS12 --ks-pass env:KEYPASS --out "$OUT" "$W/z.apk"; rm -f "$OUT.idsig"
apksigner verify --verbose "$OUT" | grep -E "^Verif|v[23] scheme"; aapt2 dump badging "$OUT" | grep -E "^package|sdkV|targetSdk|launchable|uses-perm" || true; ls -l "$OUT"

#!/usr/bin/env bash
set -euo pipefail

PROJECT_DIR="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="$PROJECT_DIR/build"
PKG_STAGING="$PROJECT_DIR/pkg_staging"

# Signature ad-hoc ("-") pour compatibilite macOS Apple Silicon (ou votre Developer ID)
APP_SIGN_ID="-"
INSTALLER_SIGN_ID=""

cd "$PROJECT_DIR"

if [[ ! -f "CMakeLists.txt" ]]; then
    echo "Erreur : CMakeLists.txt introuvable dans $PROJECT_DIR."
    exit 1
fi

# Extraction ciblee du numero de version dans project(SPX90_DSP VERSION x.y.z)
VERSION=$(python3 - <<'PY'
import re

with open("CMakeLists.txt", "r", encoding="utf-8") as f:
    txt = f.read()

m = re.search(r'project\s*\(\s*SPX90_DSP\b[^)]*?\bVERSION\s+([0-9]+(?:\.[0-9]+){1,3})', txt, re.IGNORECASE | re.DOTALL)
if not m:
    raise RuntimeError("Impossible de trouver 'project(SPX90_DSP VERSION ...)' dans CMakeLists.txt")
print(m.group(1))
PY
)

OUTPUT_PKG="$PROJECT_DIR/SPX90_DSP_v${VERSION}_macOS.pkg"

echo "=========================================="
echo "1. Compilation Release v${VERSION} (Universal)"
echo "=========================================="
cmake -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build "$BUILD_DIR" --config Release -j$(sysctl -n hw.ncpu)

echo "=========================================="
echo "2. Preparation de l'arborescence .pkg"
echo "=========================================="
rm -rf "$PKG_STAGING"
mkdir -p "$PKG_STAGING/vst3/Library/Audio/Plug-Ins/VST3"
mkdir -p "$PKG_STAGING/au/Library/Audio/Plug-Ins/Components"
mkdir -p "$PKG_STAGING/app/Applications"
mkdir -p "$PKG_STAGING/packages"

VST3_PATH=$(find "$BUILD_DIR" -name "SPX90_DSP.vst3" -type d | head -n 1)
AU_PATH=$(find "$BUILD_DIR" -name "SPX90_DSP.component" -type d | head -n 1)
APP_PATH=$(find "$BUILD_DIR" -name "SPX90_DSP.app" -type d | head -n 1)

if [[ -z "$VST3_PATH" ]]; then
    echo "Erreur : SPX90_DSP.vst3 introuvable apres compilation."
    exit 1
fi

cp -R "$VST3_PATH" "$PKG_STAGING/vst3/Library/Audio/Plug-Ins/VST3/"
echo "Copie VST3 : $VST3_PATH"

if [[ -n "$AU_PATH" ]]; then
    cp -R "$AU_PATH" "$PKG_STAGING/au/Library/Audio/Plug-Ins/Components/"
    echo "Copie AU   : $AU_PATH"
fi

if [[ -n "$APP_PATH" ]]; then
    cp -R "$APP_PATH" "$PKG_STAGING/app/Applications/"
    echo "Copie APP  : $APP_PATH"
fi

echo "=========================================="
echo "3. Signature des bundles (.vst3 / .component / .app)"
echo "=========================================="
SIGN_OPTS=(--force --deep --entitlements "$PROJECT_DIR/Assets/entitlements.plist" --sign "$APP_SIGN_ID")
if [[ "$APP_SIGN_ID" != "-" ]]; then
    SIGN_OPTS+=(--options runtime --timestamp)
fi

codesign "${SIGN_OPTS[@]}" "$PKG_STAGING/vst3/Library/Audio/Plug-Ins/VST3/SPX90_DSP.vst3"

if [[ -n "$AU_PATH" ]]; then
    codesign "${SIGN_OPTS[@]}" "$PKG_STAGING/au/Library/Audio/Plug-Ins/Components/SPX90_DSP.component"
fi

if [[ -n "$APP_PATH" ]]; then
    codesign "${SIGN_OPTS[@]}" "$PKG_STAGING/app/Applications/SPX90_DSP.app"
fi

echo "=========================================="
echo "4. Construction des paquets composants (v${VERSION})"
echo "=========================================="
PKG_ARGS=()

pkgbuild --root "$PKG_STAGING/vst3" \
         --identifier "com.custom.spx90dsp.vst3.pkg" \
         --version "$VERSION" \
         --install-location "/" \
         "$PKG_STAGING/packages/SPX90_VST3.pkg"
PKG_ARGS+=(--package "$PKG_STAGING/packages/SPX90_VST3.pkg")

if [[ -n "$AU_PATH" ]]; then
    pkgbuild --root "$PKG_STAGING/au" \
             --identifier "com.custom.spx90dsp.au.pkg" \
             --version "$VERSION" \
             --install-location "/" \
             "$PKG_STAGING/packages/SPX90_AU.pkg"
    PKG_ARGS+=(--package "$PKG_STAGING/packages/SPX90_AU.pkg")
fi

if [[ -n "$APP_PATH" ]]; then
    pkgbuild --analyze --root "$PKG_STAGING/app" "$PKG_STAGING/app_components.plist"
    /usr/libexec/PlistBuddy -c "Set :0:BundleIsRelocatable false" "$PKG_STAGING/app_components.plist"
    pkgbuild --root "$PKG_STAGING/app" \
             --component-plist "$PKG_STAGING/app_components.plist" \
             --identifier "com.custom.spx90dsp.app.pkg" \
             --version "$VERSION" \
             --install-location "/" \
             "$PKG_STAGING/packages/SPX90_Standalone.pkg"
    PKG_ARGS+=(--package "$PKG_STAGING/packages/SPX90_Standalone.pkg")
fi

echo "=========================================="
echo "5. Assemblage de l'installateur final .pkg"
echo "=========================================="
productbuild --synthesize \
             "${PKG_ARGS[@]}" \
             "$PKG_STAGING/distribution.xml"

PROD_SIGN_ARGS=()
if [[ -n "$INSTALLER_SIGN_ID" ]]; then
    PROD_SIGN_ARGS=(--sign "$INSTALLER_SIGN_ID" --timestamp)
fi

productbuild --distribution "$PKG_STAGING/distribution.xml" \
             --package-path "$PKG_STAGING/packages" \
             ${PROD_SIGN_ARGS[@]+"${PROD_SIGN_ARGS[@]}"} \
             "$OUTPUT_PKG"

rm -rf "$PKG_STAGING"

echo "=========================================="
echo "SUCCES ! Installateur complet cree :"
echo "$OUTPUT_PKG"
echo "(Inclut VST3 + Audio Unit + Standalone /Applications/SPX90_DSP.app)"
echo "=========================================="

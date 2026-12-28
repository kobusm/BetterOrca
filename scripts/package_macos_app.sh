#!/usr/bin/env bash
# Turn the app that build_release_macos.sh built into BetterOrca.app and a DMG.
#
# Usage: package_macos_app.sh [ARCH]      default: this machine's architecture
#   CODESIGN_IDENTITY   certificate to sign with; default "-", an ad-hoc signature,
#                       which is enough on the Mac that built it. Another Mac asks for
#                       confirmation unless the app is signed and notarized.
#   NOTARY_KEY, NOTARY_KEY_ID, NOTARY_ISSUER
#                       App Store Connect API key file, its ID and its issuer. When set, the
#                       DMG is sent to Apple for notarization and the ticket is stapled to it.
#                       Needs a "Developer ID Application" certificate in CODESIGN_IDENTITY.
set -euo pipefail

arch="${1:-$(uname -m)}"
identity="${CODESIGN_IDENTITY:--}"
name=BetterOrca
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
built="$root/build/$arch/OrcaSlicer/OrcaSlicer.app"
out="$root/build/$arch/$name"
app="$out/$name.app"
dmg="$root/build/$arch/${name}_Mac_$arch.dmg"

if [[ -n ${NOTARY_KEY:-} && $identity == - ]]; then
    echo "notarization needs CODESIGN_IDENTITY" >&2
    exit 1
fi
[[ -d $built ]] || { echo "not built: $built (run build_release_macos.sh first)" >&2; exit 1; }
# create_dmg needs a retry helper; the one in retry.sh waits 5 minutes, meant for CI.
retry() { "$@" || { sleep 5; "$@"; }; }
source "$root/scripts/create_dmg.sh"

rm -rf "$out"
mkdir -p "$out"
ditto "$built" "$app"
xattr -cr "$app"

# Same order as the release workflow: nested code first, the bundle last. codesign --deep
# cannot sign the bundled Python runtime.
sign_args=(--force --sign "$identity")
app_args=()
if [[ $identity != - ]]; then
    sign_args+=(--options runtime --timestamp)
    app_args+=(--entitlements "$root/scripts/disable_validation.entitlements")
fi
sparkle="$app/Contents/Frameworks/Sparkle.framework"
codesign "${sign_args[@]}" --preserve-metadata=entitlements "$sparkle/Versions/B/XPCServices/Downloader.xpc"
for nested in XPCServices/Installer.xpc Autoupdate Updater.app; do
    codesign "${sign_args[@]}" "$sparkle/Versions/B/$nested"
done
codesign "${sign_args[@]}" "$sparkle"

machos=()
while IFS= read -r f; do machos+=("$f"); done < <(
    find "$app" -type f -not -path "*/Sparkle.framework/*" -print0 |
        xargs -0 file --no-pad --mime-type -- | grep -v ' (for architecture ' |
        sed -n 's|: application/x-mach-binary$||p')
[[ ${#machos[@]} -gt 0 ]] || { echo "no Mach-O files found in $app" >&2; exit 1; }
codesign "${sign_args[@]}" ${app_args[@]+"${app_args[@]}"} "${machos[@]}"
codesign "${sign_args[@]}" ${app_args[@]+"${app_args[@]}"} "$app"
codesign --verify --deep --strict "$app"

# The app must stay separate from an installed OrcaSlicer, and must not be replaced by it:
# with an empty SUPublicEDKey the updater does not start.
plist_value() { plutil -extract "$1" raw -o - "$app/Contents/Info.plist"; }
[[ $(plist_value CFBundleName) == "$name" ]] || { echo "CFBundleName is not $name" >&2; exit 1; }
id=$(plist_value CFBundleIdentifier)
[[ -n $id && $id != com.orcaslicer.* ]] || { echo "CFBundleIdentifier '$id' belongs to OrcaSlicer" >&2; exit 1; }
[[ -z $(plist_value SUPublicEDKey) ]] || { echo "the app would update itself to the official OrcaSlicer" >&2; exit 1; }

ln -s /Applications "$out/Applications"
create_dmg "$name" "$out" "$dmg"
if [[ $identity != - ]]; then
    codesign --force --timestamp --sign "$identity" "$dmg"
fi
hdiutil verify -quiet "$dmg"
if [[ -n ${NOTARY_KEY:-} ]]; then
    # notarytool exits with 0 for a rejected upload too; stapling then fails, as there is no ticket.
    xcrun notarytool submit "$dmg" --key "$NOTARY_KEY" --key-id "$NOTARY_KEY_ID" --issuer "$NOTARY_ISSUER" --wait
    xcrun stapler staple "$dmg"
    spctl --assess --type open --context context:primary-signature "$dmg"
fi
echo "App: $app"
echo "DMG: $dmg"

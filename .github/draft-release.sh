#!/bin/sh
# A draft release of LarpRydeMe.asi, for a person to look at and publish: draft-release.sh 1.0.0
set -eu
version="${1#v}"
if ! printf '%s' "$version" | grep -qxE '[0-9]+\.[0-9]+\.[0-9]+'; then
    echo "::error::The version has to look like 1.0.0"
    exit 1
fi
if gh release view "v$version" > /dev/null 2>&1; then
    echo "::error::There is a release or a draft of v$version already"
    exit 1
fi
cat > notes.md <<'NOTES'
A ride job as an app on the in-game phone.

You need [ViceHook](https://github.com/0x000NULL/vicehook) 0.37 or newer and the game build Xbox Series 1.0.2.1. Copy `LarpRydeMe.asi` to the `mods` folder beside the game's executable and restart the game.

Based on [larp-hotbox](https://github.com/Garulf/larp-hotbox) by Garulf. Uses the ViceHook SDK (MIT, see `vicehook.txt`) and the NativeDB of [ScriptHook VI](https://github.com/modpapi/scripthook-vi) (CC BY 4.0, changed).
NOTES
gh release create "v$version" LarpRydeMe.asi LICENSES/vicehook.txt --draft --target "$GITHUB_SHA" --title "RydeMe Driver $version" --notes-file notes.md

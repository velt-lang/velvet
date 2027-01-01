# Source this: every script and agent uses the pinned compiler, never the default one.
export VELT_TOOLCHAIN=velvet
VELVET_ROOT=$(cd "$(dirname "${BASH_SOURCE[0]:-$0}")/.." && pwd)
case "$(uname -s)" in
  # Git Bash. Programs that aren't its own take C:/…, not /c/…, and it takes both.
  MINGW*|MSYS*) VELVET_ROOT=$(cygpath -m "$VELVET_ROOT"); pictures=windows ;;
  Darwin) pictures= ;;
  *) pictures=linux ;;
esac
# Where Velt keeps the names of linked compilers: in its own folder, which on Windows is not in the user's home but among the programs' data.
velt_links=${VELT_HOME:-$HOME/.velt}/links
[ -n "${VELT_HOME:-}" ] || [ -z "${LOCALAPPDATA:-}" ] || [ "$pictures" != windows ] || velt_links=$(cygpath -m "$LOCALAPPDATA")/velt/links
export VELVET_ROOT
# The framework's packages need a newer one, which scripts/framework-toolchain.sh builds under a name of its own. Where it is there it is the one. $VELVET_TOOLCHAIN: this one.
framework=velvet-$(sed -n 's/^commit=\(....\).*/\1/p' "$VELVET_ROOT/scripts/framework-toolchain.sh" 2> /dev/null)
[ ! -e "$velt_links/$framework" ] || export VELT_TOOLCHAIN=$framework
# Velt's own packages of that commit, where that script has kept them beside the compiler: velt/net/http/server is in no registry before Velt 0.7.0.
# $VELT_PACKAGES is their folder, and unset where they aren't: then scripts/framework-toolchain.sh fetches them.
# (For the programs of the common apps, which lie outside the workspace. An app names the server in its own package.velt, by git at that commit: a name in
# apps/package.local.velt would hold under apps/ alone, and every command elsewhere in the workspace would miss it.)
unset VELT_PACKAGES
# (A shell that ends at the first failure sources this too: a link that isn't there is no failure.)
velt_packages=$(cat "$velt_links/$framework" 2> /dev/null || true)
velt_packages=${velt_packages//\\//}
[ -z "$velt_packages" ] || [ ! -d "$velt_packages/packages/http-server" ] || export VELT_PACKAGES=$velt_packages/packages
[ -z "${VELVET_TOOLCHAIN:-}" ] || export VELT_TOOLCHAIN=$VELVET_TOOLCHAIN
unset framework velt_packages velt_links
# The apps name Velvet's packages by version, as anybody's do. Here they are to be the ones beside them: one name leads all to this
# checkout. (Never committed; velt reads it in every folder above an app, and the packages' workspace takes no notice.)
[ ! -d "$VELVET_ROOT/apps" ] || [ -e "$VELVET_ROOT/apps/package.local.velt" ] || cat > "$VELVET_ROOT/apps/package.local.velt" << 'END'
import type { LocalPackage } from "velt/package";

export const local: LocalPackage = {
  dependencies: { "velvet/native": { path: "../packages/native" } },
};
END
# Its own pictures in tests, where it has any (packages/golden).
if [ -n "$pictures" ]; then export VELVET_PICTURES="${VELVET_PICTURES-$pictures}"; fi
# One set of fonts for them on Linux, where it is installed (docs/epics/E14-linux.md). To see an app in the desktop's own:
# env -u FONTCONFIG_FILE velt run …
if [ "$pictures" = linux ] && [ -n "$(fc-list "Noto Sans CJK JP" family 2>/dev/null)" ]; then
  export FONTCONFIG_FILE="${FONTCONFIG_FILE-$VELVET_ROOT/scripts/fonts-linux.conf}"
fi
# No app that is run here for a picture, a test or a figure looks otherwise because of its user's settings, or changes them
# (persist, docs/epics/E7-settings.md). To run one with its own: VELVET_SETTINGS= velt run …
export VELVET_SETTINGS="${VELVET_SETTINGS-none}"
unset pictures

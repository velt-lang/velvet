# Source this: every script and agent uses the pinned compiler (toolchain/PIN), never the default one.
export VELT_TOOLCHAIN=velvet
VELVET_ROOT=$(cd "$(dirname "${BASH_SOURCE[0]:-$0}")/.." && pwd)
case "$(uname -s)" in
  # Git Bash. Programs that aren't its own take C:/…, not /c/…, and it takes both.
  MINGW*|MSYS*) VELVET_ROOT=$(cygpath -m "$VELVET_ROOT"); velvet_lib=wgpu_native.dll pictures=windows ;;
  Darwin) velvet_lib=libwgpu_native.dylib pictures= ;;
  *) velvet_lib=libwgpu_native.so pictures=linux ;;
esac
export VELVET_ROOT
export VELVET_WGPU_LIB="${VELVET_WGPU_LIB:-$VELVET_ROOT/third_party/bin/$velvet_lib}"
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
unset velvet_lib pictures

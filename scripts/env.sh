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
unset velvet_lib pictures

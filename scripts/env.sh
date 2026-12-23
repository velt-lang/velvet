# Source this: every script and agent uses the pinned compiler (toolchain/PIN), never the default one.
export VELT_TOOLCHAIN=velvet
VELVET_ROOT=$(cd "$(dirname "${BASH_SOURCE[0]:-$0}")/.." && pwd)
export VELVET_ROOT
case "$(uname -s)" in
  Darwin) velvet_lib=libwgpu_native.dylib ;;
  *)
    velvet_lib=libwgpu_native.so
    # Its own pictures in tests, where it has any (packages/golden).
    export VELVET_PICTURES="${VELVET_PICTURES-linux}" ;;
esac
export VELVET_WGPU_LIB="${VELVET_WGPU_LIB:-$VELVET_ROOT/third_party/bin/$velvet_lib}"
unset velvet_lib

# Source this: every script and agent uses the pinned compiler (toolchain/PIN), never the default one.
export VELT_TOOLCHAIN=velvet
VELVET_ROOT=$(cd "$(dirname "${BASH_SOURCE[0]:-$0}")/.." && pwd)
export VELVET_ROOT
export VELVET_WGPU_LIB="${VELVET_WGPU_LIB:-$VELVET_ROOT/third_party/bin/libwgpu_native.dylib}"

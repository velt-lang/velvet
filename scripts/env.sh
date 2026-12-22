# Source this: every script and agent uses the pinned compiler (toolchain/PIN), never the default one.
export VELT_TOOLCHAIN=veltui
VELTUI_ROOT=$(cd "$(dirname "${BASH_SOURCE[0]:-$0}")/.." && pwd)
export VELTUI_ROOT
export VELTUI_WGPU_LIB="${VELTUI_WGPU_LIB:-$VELTUI_ROOT/third_party/bin/libwgpu_native.dylib}"

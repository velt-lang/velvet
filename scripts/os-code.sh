#!/usr/bin/env bash
# scripts/os-code.sh mac|windows|linux: code that only one system has, outside its folder (native/<system>, tests/<system>): prints each line, and fails.
# It looks in packages/ and apps/ of the folder it is started in. (os-code-test.sh shows that it can fail.)
set -uo pipefail
none() { ! grep -rnE "$@" | grep .; }
case ${1:-} in
  # Apple's headers and frameworks belong in native/mac and native/ios folders and package manifests only. What a desktop's windows are made of an iPhone hasn't.
  # (The grammars of the editor's languages, which a script makes, name their own parts so: "#import-declaration".)
  mac) bad=0
    ! grep -rnE '#import|<(Cocoa|AppKit|UIKit|Metal|CoreText|QuartzCore)/|objc_msgSend' packages apps \
      --include='*.velt' --include='*.c' --include='*.h' --include='*.m' --exclude-dir=mac --exclude-dir=ios --exclude-dir=target \
      | grep -v '^packages/code-languages/src/grammars/' || bad=1
    none '<(Cocoa|AppKit)/' packages apps --include='*.velt' --include='*.c' --include='*.h' --include='*.m' --exclude-dir=mac --exclude-dir=target || bad=1
    exit $bad ;;
  # So do Windows' in native/win folders.
  windows) none -i '#include +<(windows|windowsx|winuser|dwrite|d3d1[12]|dxgi[0-9_]*|dwmapi|imm|mmdeviceapi|wincodec|xinput)\.h>' \
    packages apps --include='*.velt' --include='*.c' --include='*.h' --exclude-dir=win --exclude-dir=target ;;
  # As are Linux's in native/linux. What is the kernel's Android has too, as its kernel is Linux; a desktop's (windows, fonts, sound) it hasn't.
  linux) bad=0
    none '#include <(wayland-|X11/|xcb/|ft2build|hb|fontconfig/|alsa/|pipewire/)' \
      packages apps --include='*.c' --include='*.h' --exclude-dir=linux --exclude-dir=target --exclude-dir=webgpu || bad=1
    none '#include <(sys/(epoll|eventfd|timerfd)|linux/)' \
      packages apps --include='*.c' --include='*.h' --exclude-dir=linux --exclude-dir=android --exclude-dir=target --exclude-dir=webgpu || bad=1
    exit $bad ;;
  *) echo "usage: scripts/os-code.sh mac|windows|linux" >&2; exit 2 ;;
esac

# (internal) A clean desktop system for scripts/package/try-linux.sh: what docs/epics/E15-packaging.md asks for, Mesa's Vulkan
# on the processor in place of a graphics driver, and an X server with the tools to look at it. No Velt, no checkout.
ARG SYSTEM=debian:13-slim
FROM $SYSTEM
RUN apt-get update -qq && apt-get install -y -qq --no-install-recommends \
  mesa-vulkan-drivers libvulkan1 libfreetype6 libharfbuzz0b libfontconfig1 fonts-dejavu-core libxkbcommon0 \
  libx11-6 libxcursor1 libxi6 libxrandr2 libxfixes3 \
  xvfb x11-utils imagemagick desktop-file-utils file > /dev/null

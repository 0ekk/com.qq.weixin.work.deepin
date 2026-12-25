FROM ubuntu:26.04@sha256:c098726dd9b9733f3e885f8de0ef375206a311b0a317eadc40d347b1115fb944
ENV DEBIAN_FRONTEND=noninteractive
# The snapshot pins every package version. It is served over HTTPS, hence ca-certificates first.
# Without CUPS, SDL2, unixODBC, Valgrind and Xxf86vm the build succeeds, but functions are missing, for example printing.
RUN apt-get update \
 && apt-get install -y --no-install-recommends ca-certificates \
 && echo 'APT::Snapshot "20261220T000000Z";' > /etc/apt/apt.conf.d/50snapshot \
 && apt-get update \
 && apt-get install -y --no-install-recommends \
      bison build-essential clang-21 desktop-file-utils flex gettext git pkg-config python3 \
      g++-mingw-w64-i686 g++-mingw-w64-x86-64 gcc-mingw-w64-i686 gcc-mingw-w64-x86-64 \
      libasound2-dev libavcodec-dev libavformat-dev libavutil-dev libcups2-dev libdbus-1-dev libegl-dev \
      libfontconfig1-dev libfreetype-dev libgl-dev libgnutls28-dev libgphoto2-dev \
      libgstreamer-plugins-base1.0-dev libgstreamer1.0-dev libkrb5-dev libpcap-dev libpcsclite-dev \
      libpulse-dev libsane-dev libsdl2-dev libudev-dev libusb-1.0-0-dev libv4l-dev libvulkan-dev libvulkan1 \
      libwayland-dev libx11-dev libx11-xcb-dev libxcomposite-dev libxcursor-dev libxext-dev \
      libxfixes-dev libxi-dev libxinerama-dev libxkbcommon-dev libxkbregistry-dev libxrandr-dev \
      libxrender-dev libxxf86vm-dev ocl-icd-opencl-dev opencl-c-headers unixodbc-dev valgrind \
 && rm -rf /var/lib/apt/lists/*

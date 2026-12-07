#!/bin/bash
set -e
CROSS=aarch64-linux-gnu-
PCRE_PREFIX="$HOME/pcre2-arm64"
V=10.44
URL="https://github.com/PCRE2Project/pcre2/releases/download/pcre2-${V}/pcre2-${V}.tar.gz"
if ! curl -fsSL -o pcre2.tar.gz "$URL"; then
  V=10.42
  URL="https://github.com/PCRE2Project/pcre2/releases/download/pcre2-${V}/pcre2-${V}.tar.gz"
  curl -fsSL -o pcre2.tar.gz "$URL"
fi
tar xf pcre2.tar.gz
cd "pcre2-${V}"
./configure --host=aarch64-linux-gnu --prefix="$PCRE_PREFIX" --enable-static --disable-shared CC="${CROSS}gcc" > /tmp/pcre2-configure.log 2>&1 || { tail -n 30 /tmp/pcre2-configure.log; exit 1; }
make -j"$(nproc)" > /tmp/pcre2-make.log 2>&1 || { tail -n 30 /tmp/pcre2-make.log; exit 1; }
make install > /dev/null
cd ..
make -C selinux/libsepol/src -j"$(nproc)" CC="${CROSS}gcc" AR="${CROSS}ar" RANLIB="${CROSS}ranlib" libsepol.a
make -C selinux/libselinux/src -j"$(nproc)" CC="${CROSS}gcc" AR="${CROSS}ar" RANLIB="${CROSS}ranlib" USE_PCRE2=y CFLAGS="-O2 -I$PWD/selinux/libsepol/include -DUSE_PCRE2 -DPCRE2_CODE_UNIT_WIDTH=8 -I${PCRE_PREFIX}/include" libselinux.a
ls -l selinux/libsepol/src/libsepol.a selinux/libselinux/src/libselinux.a "$PCRE_PREFIX/lib/libpcre2-8.a"

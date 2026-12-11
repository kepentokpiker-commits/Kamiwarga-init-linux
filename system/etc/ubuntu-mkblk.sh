#!/bin/sh
n="$1"
[ -b "/dev/block/$n" ] && exit 0
mkdir -p /dev/block
read mm < "/sys/class/block/$n/dev" || exit 1
mknod "/dev/block/$n" b "${mm%:*}" "${mm#*:}"

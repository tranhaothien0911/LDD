#!/bin/sh
set -eu

MODULE="$HOME/simplebuf.ko"
NODE=/dev/simplebuf

sudo insmod "$MODULE"
trap 'sudo rm -f "$NODE"; sudo rmmod simplebuf || true' EXIT

major=$(awk '$2 == "simplebuf" {print $1; exit}' /proc/devices)
if [ -z "$major" ]; then
    echo "Cannot find simplebuf major number" >&2
    exit 1
fi

sudo mknod "$NODE" c "$major" 0
sudo chown student:student "$NODE"
sudo chmod 660 "$NODE"

trap - EXIT
echo "simplebuf ready: major=$major minor=0"
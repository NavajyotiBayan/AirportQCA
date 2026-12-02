#!/bin/sh
# Fetch QCA6174 hw3.0 firmware (used by Killer Wireless-AC 1435) from linux-firmware
# and verify pinned SHA-256 digests. Run from the repository root.
set -eu

DEST="firmware/ath10k/QCA6174/hw3.0"
BASE="https://git.kernel.org/pub/scm/linux/kernel/git/firmware/linux-firmware.git/plain/ath10k/QCA6174/hw3.0"

BOARD2_SHA=66e83dde1c9af535df1fcd17c72971a96a263357300e921b358d35a353227d60
FW6_SHA=04d3bad5efa3f9fbe3ba53fd3e25fa9b0585ed227eea8111303b4e08861f979d

mkdir -p "$DEST"

fetch() {
    name="$1"; want="$2"
    curl -fsSL "$BASE/$name" -o "$DEST/$name"
    got=$(shasum -a 256 "$DEST/$name" | awk '{print $1}')
    if [ "$got" != "$want" ]; then
        echo "SHA-256 mismatch for $name: got $got, expected $want" >&2
        echo "linux-firmware may have updated this file; review and update the pin deliberately." >&2
        rm -f "$DEST/$name"
        exit 1
    fi
    echo "ok  $name  $got"
}

fetch board-2.bin    "$BOARD2_SHA"
fetch firmware-6.bin "$FW6_SHA"

curl -fsSL "$BASE/notice_ath10k_firmware-6.txt" -o "$DEST/notice_ath10k_firmware-6.txt" || true
echo "Done. Firmware is Qualcomm Atheros licensed (see firmware/ath10k/LICENSE.QualcommAtheros_ath10k)."

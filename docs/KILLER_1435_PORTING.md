# Killer Wireless-AC 1435 (QCA6174 hw3.2) porting notes

Status: **groundwork only. Not compiled, not tested on hardware. The kext does not yet attach to the 1435.**

## Device

| Item | Value |
|---|---|
| Chip | QCA6174A, hw3.2 (target 0x05030000, chip_id 0x00340aff in a public ath10k log) |
| PCI ID | 168c:003e |
| Subsystem | 1a56:1435 or 1a56:143a |
| Firmware | linux-firmware `ath10k/QCA6174/hw3.0/firmware-6.bin` (WLAN.RM.4.4.1) |
| Board | `board-2.bin` (API 2), 90 entries, each 8124 bytes |

`board-2.bin` contains exact keys `bus=pci,vendor=168c,device=003e,subsystem-vendor=1a56,subsystem-device=1435` and `...143a`, and a generic default `bus=pci,bmi-chip-id=0,bmi-board-id=1`. Selection order (matching NOTNlCE/Ath10kMac): exact subsystem key, then default. Because the 1435 ID is non-standard, this fallback keeps unlisted subsystem IDs working.

## Added in this commit

- `kext/AirportQCA/include/qca_chip_profile.h`: chip table (QCA9377, QCA6174) and a freestanding board-2.bin parser/selector.
- `scripts/fetch-qca6174-firmware.sh`: downloads and SHA-256-verifies `board-2.bin` and `firmware-6.bin` (not committed, about 700 KB each).

## Remaining work (needs Xcode; not committed untested)

1. `Info.plist`: add `0x003e168c` to `IOPCIMatch` only together with the items below; otherwise the kext attaches and loads QCA9377 firmware onto the wrong chip.
2. `QCAPCIProvider.cpp` `probe()` (~line 49) and `AirportQCA.cpp` (~line 146): replace the `== 0x0042` test with `qcaFindChipProfile(deviceId) != NULL`.
3. `hw/QCAPCIDevice.cpp`:
   - lines 17-22: add `extern "C"` symbols for the embedded QCA6174 `firmware-6.bin` and `board-2.bin`;
   - line ~1204: IRAM banks (Ath10kMac `targetIRAMBanks`);
   - lines ~1359-1362: write the actual device ID instead of the constant `QCA9377_1_0_DEVICE_ID`;
   - lines ~1476-1490: for QCA6174 call `qcaBoard2Select()` with the PCI subsystem IDs, size-check against `boardDataSize`, log whether the fallback was used;
   - lines ~1497-1524: pick the firmware image by profile; confirm OTP load address and `ignoreOtpResult` behaviour;
   - lines ~1571-1577: keep the rx-filter reset QCA9377-only unless hardware logs show it is needed;
   - board data address for device 0x003e must be 0x401fc0 (Ath10kMac `Ath10kPayloadProfile.hpp`).
4. `kext/Makefile` (lines ~89-92 and ~141-145): add `QCA6174/hw3.0` to the `xxd -i` embedding and copy the notice file.
5. `firmware/WHENCE`: add the QCA6174 entries.

The PLL, copy-engine and BMI paths are shared with QCA9377 and were not changed. hw3.2 may need adjustments; Ath10kMac `Ath10kPCIDevice.cpp` (PLL words, BMI board upload, LZ fallback) is the working reference.

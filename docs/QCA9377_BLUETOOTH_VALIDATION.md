# QCA9377 Bluetooth validation on Tahoe

## Baseline

- Target host runs OpenCore and macOS Tahoe 26.7.3 (`25G342`) on Intel. The controller enumerates on USB as `0cf3:e500`. The Wi-Fi side uses PCI ID `168c:0042`.
- With the existing EFI, `com.ath10k.QCABluetoothFirmware` 1.0.0 and `BlueToolFixup` 2.7.2 were loaded. IORegistry showed the QCA injector attached and `FirmwareLoaded = Yes`. The system log recorded a powered-on third-party USB controller during the same boot. A later System Information check showed Bluetooth off with a null address. The trigger for that state change is unknown.
- The pinned [upstream source](https://github.com/Xtuber14/AirportQCA/commit/69005eae43da69027397f35db8aa6cc219836e46) built with Xcode 26.5 (`17F42`) and the macOS 26.5 SDK. The plist passed lint, and the executable was an unsigned `x86_64` Mach-O kext bundle. The upstream source emitted an integer conversion warning and an unused variable warning in `QCABluetoothFirmware.cpp`.
- Bring-up starts with tracing the transition between firmware initialization and macOS Bluetooth. The `FirmwareLoaded` property records the injector's result. Confirm controller power, address, and connectivity separately.

## Test EFI

1. Build the Bluetooth target and keep a copy of the working OpenCore EFI available for rollback. Stage the build on a test EFI.
2. Replace the existing `QCABluetoothFirmware.kext` in the test EFI's `EFI/OC/Kexts`. Use one enabled entry for that bundle in `Kernel > Add`.

   | OpenCore key | Value |
   | --- | --- |
   | `BundlePath` | `QCABluetoothFirmware.kext` |
   | `ExecutablePath` | `Contents/MacOS/QCABluetoothFirmware` |
   | `PlistPath` | `Contents/Info.plist` |
   | `Enabled` | true |

3. Retain the known-good Wi-Fi kext and the current `BlueToolFixup` setting for the first comparison. Check the test `config.plist` with the `ocvalidate` binary for that EFI's OpenCore version.
4. Shut down fully and boot the test EFI. If Bluetooth or Wi-Fi regresses, boot the backup EFI. Use one configuration change per follow-up run so the results can be compared.

## Collect diagnostics

Capture the same outputs after cold boot, after toggling Bluetooth, and immediately after wake. If the controller appears briefly, record when it changes state. Redact device addresses and personal device names before sharing logs.

```sh
sw_vers
kmutil showloaded | grep -E 'QCABluetoothFirmware|BlueToolFixup|AirportQCA'
ioreg -r -n 'Bluetooth USB Host Controller' -d 2 -l -w0
system_profiler SPBluetoothDataType
/usr/bin/log show --last 15m --style compact --predicate \
  '(process == "kernel" AND eventMessage CONTAINS[c] "QCABluetooth") OR process == "bluetoothd"'
```

If the controller is absent from the named IORegistry query, inspect `ioreg -p IOUSB -l -w0` for the raw USB device. In the native stack, look for controller detection, HCI initialization, and power state transitions. If the stock logs lack firmware details, add focused logging for the controller's detected ROM and patch versions, selected firmware, and handoff. Compare a run with `BlueToolFixup` disabled only after the baseline is recorded.

## Validation checklist

| Test | Pass condition |
| --- | --- |
| Cold boot | The USB device appears, the injector attaches, and Bluetooth powers on with a controller address. |
| Discovery and pairing | A known Bluetooth peripheral is discovered, pairs, and works. |
| Toggle and reconnect | Bluetooth turns back on, and the paired device reconnects and works. |
| Sleep and wake | The controller returns and the same peripheral reconnects without a reboot. |
| Wi-Fi coexistence | Wi-Fi traffic continues while the Bluetooth peripheral is in active use. |

For each test run, record the Git commit and executable SHA-256, macOS build, OpenCore version, Bluetooth USB ID, `BlueToolFixup` version and setting, and the pass or fail result for each row. Update the [branch README](../README.md#development-status) when observed results change. Keep firmware provenance and licensing with any firmware changes.

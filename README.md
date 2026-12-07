# AirportQCA Bluetooth for macOS Tahoe

The `qca9377-bluetooth` branch tracks development of `QCABluetoothFirmware.kext` for the Qualcomm Atheros QCA9377 Bluetooth controller on Intel macOS. The kext matches the controller over USB, initializes its firmware, and hands the device to the macOS Bluetooth stack.

For the tested Tahoe Wi-Fi driver, see the [`qca9377-wifi` branch](https://github.com/NavajyotiBayan/AirportQCA/tree/qca9377-wifi).

## Development status

| Check | Result |
| --- | --- |
| Target system | Intel `x86_64`, OpenCore, macOS Tahoe 26.7.3 (`25G342`) |
| Bluetooth USB ID | `0cf3:e500`, already present in the upstream match list |
| Local build | Xcode 26.5 (`17F42`) with the macOS 26.5 SDK produced an unsigned `x86_64` kext bundle |
| Existing test EFI | The installed kext attached and IORegistry reported `FirmwareLoaded = Yes`. Bluetooth was later observed off with a null controller address. |
| Validation of this branch build | Cold boot, pairing, reconnect, sleep/wake, and simultaneous Wi-Fi use are pending. |

The existing EFI observation was captured before installing a build from this branch. See the [validation guide](docs/QCA9377_BLUETOOTH_VALIDATION.md) for the baseline, pass criteria, and what to record.

## Build

Use Xcode with a macOS SDK that includes Kernel.framework headers. The build also requires `make` and `xxd`.

```sh
git clone --branch qca9377-bluetooth https://github.com/NavajyotiBayan/AirportQCA.git
cd AirportQCA
make -C kext bluetooth
plutil -lint build/QCABluetoothFirmware.kext/Contents/Info.plist
file build/QCABluetoothFirmware.kext/Contents/MacOS/QCABluetoothFirmware
```

The output is `build/QCABluetoothFirmware.kext`. For OpenCore test setup and rollback, follow the [validation guide](docs/QCA9377_BLUETOOTH_VALIDATION.md#test-efi).

## Source and licensing

- [Xtuber14's AirportQCA baseline](https://github.com/Xtuber14/AirportQCA/commit/69005eae43da69027397f35db8aa6cc219836e46)
- [Bluetooth kext source](kext/QCABluetooth) and [bundled firmware](firmware/qca)
- [Upstream engineering notes](docs/README.md)
- [GPL-3.0 source license](LICENSE), [firmware license](kext/QCABluetooth/FIRMWARE-LICENSE.txt), and [firmware notice](kext/QCABluetooth/FIRMWARE-NOTICE.txt)

# U-Boot · Infinix Note 12 Pro (X676B)

[English](README.md) · [Русский](README.ru.md) · [Releases](https://github.com/mnnoee/u-boot-mtk-g99/releases) · [Documentation](docs/README.md)

A port of U-Boot 2025.10-rc5 for the Infinix X676B with MediaTek Helio G99 (MT6789). It replaces LK in the boot chain and provides a console for booting Linux, accessing storage and inspecting hardware.

> [!IMPORTANT]
> The image targets the X676B. Other Helio G99 devices are untested and may use different power sequencing, pin assignments or boot formats.
>
> Provide your own kernel and root filesystem. An incompatible bootloader can leave the phone unable to start. Back up the original LK and verify that you have a working recovery method before installation.

## Release v270

[Download the image and SHA256SUMS](https://github.com/mnnoee/u-boot-mtk-g99/releases/tag/x676b-v270)

The file `uboot-lk-x676b-v270.img` uses the LK container format. Save both files in the same directory and verify the checksum.

```sh
sha256sum -c SHA256SUMS
```

The default environment starts the USB CDC ACM console and scans UFS. It does not automatically start an installed OS. The build and container contents have been checked. This release has not yet been boot-tested on hardware.

## Hardware support on X676B

| Subsystem | Verified on the device |
| --- | --- |
| [microSD](docs/hardware/sd-card-msdc1.md) | MSDC1 detects the card. Tested on v267 with an SD 3.0 card at 116.5 GiB, 50 MHz, 4-bit. |
| [USB](docs/hardware/usb.md) | CDC ACM console, fastboot and USB mass storage (UMS) |
| UFS 2.2 | Internal storage access through SCSI |
| [AMOLED](docs/hardware/display.md) | Text output on the built-in 1080 × 2400 panel |
| [Buttons](docs/hardware/buttons.md) | Volume up and down |

### Console checks

Insert a microSD card before powering on. Open the USB CDC ACM serial port and enter these commands at the U-Boot prompt. They do not write to storage.

```text
version
mmc list
mmc rescan
mmc info
```

Check capacity, speed mode and bus width in `mmc info`. Card detection alone does not establish that Linux can boot from the card.

## Build from source

Install GNU Make, a host C compiler, an AArch64 GNU cross-toolchain, Python 3, Bison, Flex, dtc and OpenSSL development headers.

```sh
git clone --branch mt6789-stable https://github.com/mnnoee/u-boot-mtk-g99.git
cd u-boot-mtk-g99
export CROSS_COMPILE=aarch64-linux-gnu-
make mt6789_infinix_x676b_defconfig
make -j"$(nproc)"
```

The build produces a raw `u-boot.bin`. To package it, install the Python module `liblk` and use a copy of the original `lk_a.img` from your X676B. The packer replaces the `lk` component and keeps the remaining container components.

```sh
python3 gimme-uboot.py lk_a.img u-boot.bin uboot-lk-x676b.img
sha256sum uboot-lk-x676b.img
```

## Source and documentation

- [Defconfig](configs/mt6789_infinix_x676b_defconfig) · [Device tree](arch/arm/dts/mt6789-infinix-x676b.dts) · [U-Boot environment](board/mediatek/mtk-phone.env)
- [Hardware compatibility](docs/compatibility.md) · [Design decisions](docs/decisions/README.md)
- [Linux 7.4 for X676B](https://github.com/mnnoee/linux-mainline-mt6789-x676b/tree/x676b-7.4)
- [Original fork](https://github.com/ellyq/u-boot-mtk-g99) · [U-Boot README](README.u-boot) · [Licensing](Licenses/README)

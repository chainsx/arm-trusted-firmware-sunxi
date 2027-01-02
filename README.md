# Trusted Firmware-A for Radxa Cubie A7Z

The [Allwinner A733 platform](plat/allwinner/sun60i_a733) provides BL31 and native PSCI for eight CPU cores.
For a standalone build, fetch DTC once and reserve space for the vendor BOOT0 monitor header.

```sh
git submodule update --init --depth=1 contrib/dtc
make -j"$(nproc)" CROSS_COMPILE=aarch64-linux-gnu- PLAT=sun60i_a733 SUNXI_BOOT0_HEADER=1 bl31
```

Find `bl31.bin` and `bl31/bl31.elf` under `build/sun60i_a733/release/`.
Place both files in the same directory before running the [TOC1 packer](https://github.com/chainsx/build/tree/a733/mainline).
BL31 starts at `0x48001000` and passes control to [U-Boot](https://github.com/chainsx/u-boot-sunxi/tree/main) at `0x4a000000`.

The boot CPU must discover its GIC redistributor before platform setup.
Look for `BL31: Detected Allwinner` on UART0 at 115200 8N1.

[TF-A documentation](readme.rst)

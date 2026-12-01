# QEMU model of the SC-OBC Module V1, used by runqemu

# Board revision and grade in the QEMU hardware device tree names. The main
# processor has the boot flash of the board, and the safety processor
# reports the board revision and grade.
SCOBC_QEMU_BOARD ?= "revb"
SCOBC_QEMU_BOARD:scobc-v1-reva = "reva"
SCOBC_QEMU_BOARD:scobc-v1-reva:scobc-v1-devgrade = "devgrade-reva"
SCOBC_QEMU_BOARD:scobc-v1-revb = "revb"
SCOBC_QEMU_BOARD:scobc-v1-revb:scobc-v1-devgrade = "devgrade-revb"
# Rev. A has the same main processor parts in both grades
SCOBC_QEMU_PS_BOARD ?= "${SCOBC_QEMU_BOARD}"
SCOBC_QEMU_PS_BOARD:scobc-v1-reva = "reva"

# QEMU hardware device trees
QEMU_HW_DTB_PS ?= "${QEMU_HW_DTB_PATH}/board-scobc-v1-${SCOBC_QEMU_PS_BOARD}-ps-virt.dtb"
QEMU_HW_DTB_PMC ?= "${QEMU_HW_DTB_PATH}/board-versal-xcve2302-pmc-virt.dtb"
QEMU_HW_DTB_SP ?= "${QEMU_HW_DTB_PATH}/board-scobc-v1-${SCOBC_QEMU_BOARD}-sp-virt.dtb"

# Boot (stage 1) source: sd, emmc or qspi
SCOBC_QEMU_BOOT_SOURCE ??= "sd"
# Source of the OS image: sd or emmc
SCOBC_QEMU_OS_SOURCE ??= "sd"

# Run the safety processor alongside the Versal model
ENABLE_SP_EMULATION ??= "1"
# Attach a blank SD card image when the OS runs from eMMC (default: no card
# inserted, matching an empty SD slot on real hardware)
SCOBC_QEMU_SD_CARD ??= "0"

MACHINEOVERRIDES .= ":scobc-qemu-boot-${SCOBC_QEMU_BOOT_SOURCE}:scobc-qemu-os-${SCOBC_QEMU_OS_SOURCE}"
MACHINEOVERRIDES .= "${@':scobc-qemu-sp' if bb.utils.to_boolean(d.getVar('ENABLE_SP_EMULATION'), False) else ''}"
MACHINEOVERRIDES .= "${@':scobc-qemu-sd-card' if bb.utils.to_boolean(d.getVar('SCOBC_QEMU_SD_CARD'), False) else ''}"

# The board has 4 GB of DDR memory
QB_MEM ?= "-m 4G"

# The RPU firmware bundled into boot.bin prints to the second PL011. QEMU
# does not wait for a connection, so output before connecting is lost.
# Use a chardev, as the multiarch wrapper swaps "tcp:127.0.0.1:" arguments
# with the runqemu slirp network options. The hardware device tree binds
# the UART to the chardev named serial3.
SCOBC_QEMU_RPU_SERIAL ?= "-chardev socket,id=serial3,host=127.0.0.1,port=4321,server=on,wait=off -serial chardev:serial3"
QEMU_HW_SERIAL ?= "-serial null -serial null -serial mon:stdio ${@ \
    d.getVar('SCOBC_QEMU_RPU_SERIAL') \
    if bb.utils.to_boolean(d.getVar('ENABLE_RPU_FIRMWARE'), False) \
    else '-serial null'}"

# Boot from SD controller 0 like the real hardware, instead of boot mode 5
# which uses SD controller 1 in 2.0 mode
QEMU_HW_BOOT_MODE ?= "3"
QEMU_HW_BOOT_MODE:scobc-qemu-boot-emmc = "6"
QEMU_HW_BOOT_MODE:scobc-qemu-boot-qspi = "2"

QEMU_HW_SD_DRIVE_INDEX ?= "0"
QEMU_HW_SD_DRIVE_INDEX:scobc-qemu-os-emmc = "3"

# Persistent sparse backing image for the secondary MMC device.
# eMMC is soldered on the module (32 GiB on Rev. B, 64 GiB on Rev. A) and is
# always attached; the SD card slot is removable and only attached in eMMC mode
# when SCOBC_QEMU_SD_CARD is enabled (16 GiB default).
SCOBC_QEMU_EMMC_SIZE ?= "34359738368"
SCOBC_QEMU_EMMC_SIZE:scobc-v1-reva = "68719476736"
SCOBC_QEMU_SD_SIZE ?= "17179869184"

SCOBC_QEMU_SECONDARY_STORAGE_SIZE ?= "${SCOBC_QEMU_EMMC_SIZE}"
SCOBC_QEMU_SECONDARY_STORAGE_SIZE:scobc-qemu-os-emmc = "${SCOBC_QEMU_SD_SIZE}"
SCOBC_QEMU_SECONDARY_STORAGE_IMAGE ?= "qemu-emmc-${MACHINE}.img"
SCOBC_QEMU_SECONDARY_STORAGE_IMAGE:scobc-qemu-os-emmc = "qemu-sd-${MACHINE}.img"

EXTRA_IMAGEDEPENDS:append:scobc-qemu-os-sd = " qemu-mmc-image"
EXTRA_IMAGEDEPENDS:append:scobc-qemu-os-emmc:scobc-qemu-sd-card = " qemu-mmc-image"

QB_OPT_APPEND:append:scobc-qemu-os-sd = " \
    -drive file=@DEPLOY_DIR_IMAGE@/${SCOBC_QEMU_SECONDARY_STORAGE_IMAGE},if=sd,format=raw,index=3"
QB_OPT_APPEND:append:scobc-qemu-os-emmc:scobc-qemu-sd-card = " \
    -drive file=@DEPLOY_DIR_IMAGE@/${SCOBC_QEMU_SECONDARY_STORAGE_IMAGE},if=sd,format=raw,index=0"

# Both QSPI flashes read the padded boot image from xilinx-bootbin
QB_OPT_APPEND:append:scobc-qemu-boot-qspi = " \
    -drive file=@DEPLOY_DIR_IMAGE@/qemu-qspi-${MACHINE}.bin,if=mtd,format=raw,index=0,readonly=on \
    -drive file=@DEPLOY_DIR_IMAGE@/qemu-qspi-${MACHINE}.bin,if=mtd,format=raw,index=1,readonly=on"

# Persistent backing image for the HiRel memory on QSPI CS1 (drive index 2).
# Rev. A has a 1 MiB F-RAM; Rev. B has an 8 MiB MRAM in both grades.
SCOBC_QEMU_HIREL_SIZE ?= "8388608"
SCOBC_QEMU_HIREL_SIZE:scobc-v1-reva = "1048576"
SCOBC_QEMU_HIREL_IMAGE ?= "qemu-hirel-${MACHINE}.bin"

EXTRA_IMAGEDEPENDS:append = " qemu-hirel-image"

QB_OPT_APPEND:append = " \
    -drive file=@DEPLOY_DIR_IMAGE@/${SCOBC_QEMU_HIREL_IMAGE},if=mtd,format=raw,index=2"

# Run the safety processor QEMU alongside the Versal instances and connect
# it to SPI1 over remote-port. The multiarch wrapper starts the riscv32
# instance given with -asu-args in the common machine path, where both
# sides find the remote-port socket.
SCOBC_QEMU_SP_SERIAL ?= "-serial tcp:127.0.0.1:4322,server=on,wait=off"
# Human monitor for qom-set on the sensor models
SCOBC_QEMU_SP_MONITOR ?= "-monitor tcp:127.0.0.1:4323,server=on,wait=off"

QEMU_HW_DTB_PS:scobc-qemu-sp = "${QEMU_HW_DTB_PATH}/board-scobc-v1-${SCOBC_QEMU_PS_BOARD}-ps-sp-virt.dtb"
# The safety processor resets the whole Versal, so the PMC instance has to
# reset with the main processor instance
QEMU_HW_DTB_PMC:scobc-qemu-sp = "${QEMU_HW_DTB_PATH}/board-scobc-v1-pmc-sp-virt.dtb"

EXTRA_IMAGEDEPENDS:append:scobc-qemu-sp = " sp-firmware"

QB_OPT_APPEND:append:scobc-qemu-sp = " -asu-args '-M riscv-fdt \
    -hw-dtb @DEPLOY_DIR_IMAGE@/${QEMU_HW_DTB_SP} \
    -device loader,file=@DEPLOY_DIR_IMAGE@/sp-firmware.elf,cpu-num=0 \
    -nodefaults -display none ${SCOBC_QEMU_SP_SERIAL} ${SCOBC_QEMU_SP_MONITOR}'"

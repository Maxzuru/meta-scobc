SUMMARY = "Blank secondary MMC backing image for SC-OBC V1 QEMU"
DESCRIPTION = "Deploys a blank sparse raw backing image for the secondary SD or \
eMMC device emulated by QEMU so both storage controllers are populated."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SCOBC_QEMU_SECONDARY_STORAGE_SIZE ??= "34359738368"
SCOBC_QEMU_SECONDARY_STORAGE_IMAGE ??= "qemu-emmc-${MACHINE}.img"

S = "${WORKDIR}"
COMPATIBLE_MACHINE = "scobc-v1-generic"
PACKAGE_ARCH = "${MACHINE_ARCH}"
INHIBIT_DEFAULT_DEPS = "1"

inherit deploy nopackages

do_fetch[noexec] = "1"
do_unpack[noexec] = "1"
do_patch[noexec] = "1"
do_configure[noexec] = "1"
do_compile[noexec] = "1"
do_install[noexec] = "1"

python do_deploy() {
    import os

    size = int(d.getVar("SCOBC_QEMU_SECONDARY_STORAGE_SIZE"))
    if size <= 0 or (size & (size - 1)) != 0:
        bb.fatal(
            f"SCOBC_QEMU_SECONDARY_STORAGE_SIZE ({size}) must be a positive power of two"
        )

    deploydir = d.getVar("DEPLOYDIR")
    os.makedirs(deploydir, exist_ok=True)
    out = os.path.join(deploydir, d.getVar("SCOBC_QEMU_SECONDARY_STORAGE_IMAGE"))

    with open(out, "wb") as f:
        f.truncate(size)
}
addtask deploy after do_install before do_build

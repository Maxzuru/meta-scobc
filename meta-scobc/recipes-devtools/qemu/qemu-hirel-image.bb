SUMMARY = "Blank HiRel memory backing image for SC-OBC V1 QEMU"
DESCRIPTION = "Deploys a blank 0xff-filled backing image for the high-reliability \
QSPI memory (CS1) emulated by QEMU so writes persist across reboots."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SCOBC_QEMU_HIREL_SIZE ??= "8388608"
SCOBC_QEMU_HIREL_IMAGE ??= "qemu-hirel-${MACHINE}.bin"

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

    size = int(d.getVar("SCOBC_QEMU_HIREL_SIZE"))
    deploydir = d.getVar("DEPLOYDIR")
    os.makedirs(deploydir, exist_ok=True)
    out = os.path.join(deploydir, d.getVar("SCOBC_QEMU_HIREL_IMAGE"))

    chunk = b"\xff" * 65536
    full, rem = divmod(size, len(chunk))
    with open(out, "wb") as f:
        for _ in range(full):
            f.write(chunk)
        if rem:
            f.write(b"\xff" * rem)
}
addtask deploy after do_install before do_build

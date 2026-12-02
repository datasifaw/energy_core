SUMMARY = "Minimal ARM64 EnergiCore image"
LICENSE = "MIT"
inherit core-image
IMAGE_INSTALL += "energicore sqlite3"
IMAGE_FSTYPES = "ext4 tar.gz"
IMAGE_ROOTFS_EXTRA_SPACE = "131072"

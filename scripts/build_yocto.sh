#!/usr/bin/env bash
set -eo pipefail
cd /work
for repo in poky meta-openembedded; do
 if [[ ! -d "$repo/.git" ]]; then
   if [[ $repo == poky ]]; then url=https://git.yoctoproject.org/poky; else url=https://github.com/openembedded/meta-openembedded.git; fi
   git clone --branch scarthgap --single-branch "$url" "$repo"
 fi
 [[ $(git -C "$repo" branch --show-current) == scarthgap ]] || { echo "Wrong branch: $repo"; exit 1; }
 git -C "$repo" diff --quiet
 git -C "$repo" diff --cached --quiet
 git -C "$repo" rev-parse HEAD
done
{ git -C poky rev-parse HEAD; git -C meta-openembedded rev-parse HEAD; sha256sum sources/energicore-src.tar.gz; } > source-revisions.txt
source /work/poky/oe-init-build-env /work/build
cat > conf/bblayers.conf <<'CONF'
BBLAYERS ?= " /work/poky/meta /work/poky/meta-poky /work/poky/meta-yocto-bsp /work/meta-openembedded/meta-oe /project/yocto/meta-energicore "
CONF
cat > conf/local.conf <<'CONF'
MACHINE = "qemuarm64"
DISTRO = "poky"
DISTRO_FEATURES:append = " systemd usrmerge"
VIRTUAL-RUNTIME_init_manager = "systemd"
VIRTUAL-RUNTIME_initscripts = ""
DISTRO_FEATURES_BACKFILL_CONSIDERED += "sysvinit"
PACKAGE_CLASSES = "package_ipk"
BB_NUMBER_THREADS = "3"
PARALLEL_MAKE = "-j 3"
DL_DIR = "/work/downloads"
SSTATE_DIR = "/work/sstate-cache"
ENERGICORE_SOURCE_DIR = "/work/sources"
INHERIT += "rm_work"
CONF
bitbake-layers show-layers
bitbake-layers show-recipes energicore libmodbus sqlite3
bitbake -p
bitbake energicore-image
manifest=$(find tmp/deploy/images/qemuarm64 -maxdepth 1 -name 'energicore-image*.manifest' -print -quit)
[[ -n $manifest ]]
grep -E '^energicore[[:space:]]' "$manifest"
grep -E '^libmodbus[[:space:]]' "$manifest"
grep -E '^systemd[[:space:]]' "$manifest"
find tmp/deploy/images/qemuarm64 -maxdepth 1 -name 'energicore-image*.ext4' | grep .
find tmp/deploy/images/qemuarm64 -maxdepth 1 -name 'Image*' | grep .
echo '[PASS] ARM64 image and package manifest generated'

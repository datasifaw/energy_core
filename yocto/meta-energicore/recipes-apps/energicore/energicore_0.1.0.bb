SUMMARY = "EnergiCore embedded energy monitoring application"
DESCRIPTION = "C++ electrical acquisition, Modbus TCP and SQLite persistence"
# No distribution license has been selected for the project yet.
LICENSE = "CLOSED"
DEPENDS = "libmodbus sqlite3"
FILESEXTRAPATHS:prepend := "${ENERGICORE_SOURCE_DIR}:"
SRC_URI = "file://energicore-src.tar.gz"
S = "${WORKDIR}/energicore-src"
inherit cmake pkgconfig systemd useradd
EXTRA_OECMAKE = "-DBUILD_TESTING=OFF -DENERGICORE_ENABLE_MODBUS=ON"
SYSTEMD_SERVICE:${PN} = "energicore.service"
SYSTEMD_AUTO_ENABLE = "enable"
USERADD_PACKAGES = "${PN}"
GROUPADD_PARAM:${PN} = "--system energicore"
USERADD_PARAM:${PN} = "--system --gid energicore --home-dir /var/lib/energicore --no-create-home --shell /sbin/nologin energicore"
do_install:append() {
    install -d ${D}${systemd_system_unitdir} ${D}${sysconfdir}/energicore
    sed -e 's|/opt/energicore/bin/|${bindir}/|g' ${S}/deploy/systemd/energicore.service > ${D}${systemd_system_unitdir}/energicore.service
    chmod 0644 ${D}${systemd_system_unitdir}/energicore.service
    install -m 0640 ${S}/deploy/systemd/energicore.conf ${D}${sysconfdir}/energicore/energicore.conf
    chown root:energicore ${D}${sysconfdir}/energicore/energicore.conf
}
FILES:${PN} += "${systemd_system_unitdir}/energicore.service ${sysconfdir}/energicore/energicore.conf"
CONFFILES:${PN} += "${sysconfdir}/energicore/energicore.conf"

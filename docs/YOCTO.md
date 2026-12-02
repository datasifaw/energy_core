# EnergiCore - Yocto Project and BitBake

The build uses Ubuntu 24.04 in Docker, Poky Scarthgap, meta-oe and a custom
meta-energicore layer targeting qemuarm64. The application is packaged from
an archive of committed source files. Source revisions and the archive hash
are recorded in build/yocto-work/source-revisions.txt. Existing checkouts and
build caches are reused. The initial branch checkout is not a fixed release pin.

The recipe uses CLOSED as a temporary licensing declaration until the project
owner selects a license. Do not treat this as a distribution permission.

The target uses systemd and a dedicated non-root user. The service executable
is installed in the target's standard bindir rather than the native /opt path.
The runtime configuration retains the loopback Modbus endpoint and SQLite paths.

Run the Sprint 6 bootstrap from WSL with Docker Desktop running. The build
runs as the host UID/GID, with no privileged container or Docker socket mount.
The seccomp profile is disabled for BitBake namespace operations. Build only
trusted sources in this container. Downloads and caches remain under ignored
build/yocto-work. No existing Docker volumes or images are removed.

Image output: build/yocto-work/build/tmp/deploy/images/qemuarm64/.
Boot and runtime tests are deferred to Sprint 7. A successful image build does
not prove successful target boot or service startup.

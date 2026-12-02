# EnergiCore - Embedded Linux and System Integration

## Deployment architecture

```mermaid
flowchart TD
    A[systemd PID 1] --> B[energicore.service]
    B --> C[Unprivileged EnergiCore process]
    D["/etc/energicore/energicore.conf"] --> C
    C --> E[Acquisition worker]
    C --> F[Modbus TCP on loopback]
    E --> G[SQLite state directory]
    C --> H[journald and application log]
    B --> I[Restart on failure]
```

## Filesystem hierarchy

| Path | Purpose |
|---|---|
| `/opt/energicore/bin` | Installed native executables |
| `/etc/energicore/energicore.conf` | Root-owned runtime configuration |
| `/etc/systemd/system/energicore.service` | Service unit |
| `/var/lib/energicore` | Persistent SQLite sessions and measurements |
| `/var/log/energicore` | Application log |

The systemd manager creates the state and log directories for the dedicated
`energicore` account. The process does not run as root. The filesystem is
restricted by systemd and the application listens only on 127.0.0.1.

## Deployment

Build and install into a local staging directory using CMake, then run:

```bash
bash scripts/install_service.sh build/linux-install
bash scripts/test_service.sh build/modbus-venv/bin/python
```

Existing custom configurations or different units are not overwritten.
The installer does not remove measurement history. An existing service may
be stopped during installation. A previous executable is retained alongside
its replacement for manual recovery.

## Administration

```bash
systemctl status energicore.service --no-pager
sudo journalctl -u energicore.service -n 50 --no-pager
sudo systemctl restart energicore.service
sudo systemctl stop energicore.service
sudo systemctl start energicore.service
sudo systemctl disable --now energicore.service
sudo sqlite3 /var/lib/energicore/energicore.sqlite3 'SELECT COUNT(*) FROM measurements;'
```

## Lifecycle and failure recovery

SIGTERM requests a graceful worker shutdown. A failure triggers a restart
after two seconds, subject to the configured start-rate limit. Integration
tests intentionally terminate the service with SIGKILL once to verify crash
recovery. The database is checked for integrity after recovery.

## Limitations

This sprint targets native Linux under WSL2. Enabling the unit means it starts
when the Linux distribution and its systemd target start; this does not
configure Windows boot startup or guarantee that WSL remains running.
The service stays enabled and running after successful testing, using port
1502. Stop or disable it before conflicting manual server demos. Logs and
measurements grow without a retention policy. No real-time scheduling or
remote network exposure is introduced. Yocto packaging follows in Sprint 6.

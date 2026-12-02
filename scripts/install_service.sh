#!/usr/bin/env bash
# Install only EnergiCore-owned paths; preserve existing configuration and state.
set -Eeuo pipefail
[[ $# == 1 ]] || { echo 'Usage: install_service.sh <staged-install-directory>'; exit 2; }
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
stage=$(realpath "$1")
for binary in energicore energicore_modbus; do test -x "$stage/bin/$binary"; done
sudo -v
unit=/etc/systemd/system/energicore.service
config=/etc/energicore/energicore.conf
# Avoid overwriting an unrelated existing system service or a customized configuration.
if sudo test -e "$unit" && ! sudo cmp -s "$unit" "$root/deploy/systemd/energicore.service"; then
    echo '[ERROR] Existing unit differs; inspect it before replacing.'; exit 1
fi
if sudo test -e "$config" && ! sudo cmp -s "$config" "$root/deploy/systemd/energicore.conf"; then
    echo '[ERROR] Existing service configuration differs; preserved. Review it before automated tests.'; exit 1
fi
if ! getent passwd energicore >/dev/null; then
    if ! getent group energicore >/dev/null; then sudo groupadd --system energicore; fi
    sudo useradd --system --gid energicore --home-dir /var/lib/energicore --shell /usr/sbin/nologin energicore
fi
[[ $(id -u energicore) != 0 && $(id -gn energicore) == energicore ]] || { echo '[ERROR] Unexpected service account'; exit 1; }
if sudo test -e "$unit"; then sudo systemctl stop energicore.service; fi
# Detect any other process already occupying the configured TCP port.
python3 - <<'PY'
import socket
with socket.socket() as s:
    s.setsockopt(socket.SOL_SOCKET,socket.SO_REUSEADDR,1)
    try: s.bind(('127.0.0.1',1502))
    except OSError as exc: raise SystemExit(f'[ERROR] Port 1502 is busy: {exc}')
PY
sudo install -d -o root -g root -m 0755 /opt/energicore/bin /etc/energicore
for binary in energicore energicore_modbus; do
    if sudo test -e "/opt/energicore/bin/$binary"; then
        sudo cp -p "/opt/energicore/bin/$binary" "/opt/energicore/bin/$binary.previous"
    fi
    sudo install -o root -g root -m 0755 "$stage/bin/$binary" "/opt/energicore/bin/$binary"
done
if ! sudo test -e "$config"; then
    sudo install -o root -g energicore -m 0640 "$root/deploy/systemd/energicore.conf" "$config"
fi
sudo install -o root -g root -m 0644 "$root/deploy/systemd/energicore.service" "$unit"
sudo systemd-analyze verify "$unit"
sudo systemctl daemon-reload
if systemctl is-failed --quiet energicore.service; then sudo systemctl reset-failed energicore.service; fi
sudo systemctl enable --now energicore.service
echo '[PASS] Service installed and enabled'

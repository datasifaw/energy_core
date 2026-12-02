#!/usr/bin/env bash
set -Eeuo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
PYTHON=${1:-build/modbus-venv/bin/python}
UNIT=energicore.service
DB=/var/lib/energicore/energicore.sqlite3
LOG=/var/log/energicore/energicore.log
sudo -v
query() { sudo sqlite3 -cmd '.timeout 3000' "$DB" "$1"; }
wait_ready() {
    local old_pid=${1:-0} pid
    for attempt in {1..30}; do
        pid=$(systemctl show -p MainPID --value "$UNIT")
        if [[ $pid =~ ^[0-9]+$ && $pid != 0 && $pid != "$old_pid" ]] && systemctl is-active --quiet "$UNIT"; then
            if "$PYTHON" - <<'PY'
import sys
sys.path.insert(0,'simulation')
from modbus_client import ModbusTcpClient, read_measurement
c=ModbusTcpClient('127.0.0.1',port=1502,timeout=1)
try:
    if not c.connect(): raise SystemExit(1)
    m=read_measurement(c)
    assert m['sample_counter'] > 0 and m['status'] == 1
finally: c.close()
PY
            then return 0; fi
        fi
        sleep 1
    done
    sudo journalctl -u "$UNIT" -n 40 --no-pager
    echo '[ERROR] Service did not become ready'; return 1
}
wait_ready
systemctl is-enabled --quiet "$UNIT"
[[ $(systemctl show -p User --value "$UNIT") == energicore ]]
pid=$(systemctl show -p MainPID --value "$UNIT")
[[ $(ps -o uid= -p "$pid" | xargs) == "$(id -u energicore)" ]]
sudo test -s "$LOG"
echo '[PASS] Enabled service, non-root process, Modbus TCP and log file'
first=$(query 'SELECT COUNT(*) FROM measurements;')
sleep 3
second=$(query 'SELECT COUNT(*) FROM measurements;')
(( second > first ))
echo '[PASS] Autonomous database acquisition'
# Normal shutdown must not trigger Restart=on-failure.
sudo systemctl stop "$UNIT"
[[ $(systemctl show -p ActiveState --value "$UNIT") == inactive ]]
[[ $(systemctl show -p ExecMainStatus --value "$UNIT") == 0 ]]
sleep 3
[[ $(systemctl show -p ActiveState --value "$UNIT") == inactive ]]
echo '[PASS] Graceful SIGTERM shutdown'
sessions=$(query 'SELECT COUNT(*) FROM sessions;')
sudo systemctl start "$UNIT"
wait_ready "$pid"
(( $(query 'SELECT COUNT(*) FROM sessions;') > sessions ))
echo '[PASS] Start after stop and persistent history'
# Deliberately terminate only the tested application's main process.
pid=$(systemctl show -p MainPID --value "$UNIT")
[[ $pid =~ ^[0-9]+$ && $pid -gt 1 ]]
sessions=$(query 'SELECT COUNT(*) FROM sessions;')
restarts=$(systemctl show -p NRestarts --value "$UNIT")
sudo systemctl kill --signal=SIGKILL "$UNIT"
wait_ready "$pid"
(( $(systemctl show -p NRestarts --value "$UNIT") > restarts ))
(( $(query 'SELECT COUNT(*) FROM sessions;') > sessions ))
(( $(query 'SELECT COUNT(*) FROM measurements;') >= second ))
[[ $(query 'PRAGMA integrity_check;') == ok ]]
echo '[PASS] Automatic crash recovery and SQLite integrity'
sudo journalctl -u "$UNIT" -n 30 --no-pager
systemctl show "$UNIT" -p ActiveState -p SubState -p MainPID -p NRestarts -p User
sudo stat -c '%U:%G %a %n' "$DB" "$LOG" /etc/energicore/energicore.conf
echo '[PASS] journald and runtime file ownership inspection'

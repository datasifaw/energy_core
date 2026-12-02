"""Exercise configured persistence, including acquisition without a TCP client."""

from contextlib import closing
from pathlib import Path
import socket
import sqlite3
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "simulation"))
from modbus_client import ModbusTcpClient, read_measurement


def free_port():
    with socket.socket() as sock:
        sock.bind(("127.0.0.1", 0))
        return sock.getsockname()[1]


def query(db, sql, parameters=()):
    with closing(sqlite3.connect(db, timeout=1)) as connection:
        return connection.execute(sql, parameters).fetchall()


def write_config(root, port):
    path = root / "runtime.conf"
    path.write_text(
        f"port={port}\nsample_period_ms=100\nlog_level=debug\n"
        f"log_path={root / 'runtime.log'}\n"
        f"database_path={root / 'measurements.sqlite3'}\n",
        encoding="utf-8",
    )
    return path


def wait_for_samples(server, db, expected_sessions, minimum_samples):
    deadline = time.monotonic() + 15
    while time.monotonic() < deadline:
        if server.poll() is not None:
            raise RuntimeError(f"Server stopped early: {server.returncode}")
        if db.is_file():
            try:
                sessions = query(db, "SELECT id FROM sessions ORDER BY id")
                if len(sessions) >= expected_sessions:
                    session = sessions[-1][0]
                    count = query(db, "SELECT count(*) FROM measurements WHERE session_id=?", (session,))[0][0]
                    if count >= minimum_samples:
                        return session
            except sqlite3.OperationalError:
                pass
        time.sleep(0.05)
    raise RuntimeError("Timed out waiting for persisted measurements")


def stop_server(server):
    if server.poll() is None:
        server.terminate()
    try:
        server.wait(timeout=8)
    except subprocess.TimeoutExpired:
        server.kill()
        server.wait()
        raise RuntimeError("Server failed to stop gracefully")
    if server.returncode != 0:
        raise RuntimeError(f"Server exited with {server.returncode}")


def run_session(executable, root, session_number, connect):
    port = free_port()
    config = write_config(root, port)
    db = root / "measurements.sqlite3"
    log = root / f"server-{session_number}.txt"
    with log.open("w", encoding="utf-8") as output:
        server = subprocess.Popen([executable, "--config", str(config)], stdout=output, stderr=subprocess.STDOUT)
    client = None
    try:
        # No client is connected yet. The acquisition worker must save samples independently.
        session = wait_for_samples(server, db, session_number, 3)
        if connect:
            deadline = time.monotonic() + 5
            while time.monotonic() < deadline:
                client = ModbusTcpClient("127.0.0.1", port=port, timeout=1)
                if client.connect():
                    break
                client.close()
                time.sleep(0.1)
            else:
                raise RuntimeError("Cannot connect to configured Modbus server")
            measurement = read_measurement(client)
            rows = query(db, "SELECT voltage_v,current_a,active_power_w,energy_kwh,power_factor FROM measurements WHERE session_id=? AND sample_counter=?", (session, measurement["sample_counter"]))
            assert len(rows) == 1, "A published Modbus sample must already be persisted"
            for key, stored, tolerance in zip(
                ("voltage_v", "current_a", "active_power_w", "energy_kwh", "power_factor"),
                rows[0],
                (0.00501, 0.000501, 0.00501, 0.000000501, 0.000501),
            ):
                assert abs(measurement[key] - stored) <= tolerance, (key, measurement[key], stored)
            assert measurement["status"] == 1
    finally:
        if client is not None:
            client.close()
        try:
            stop_server(server)
        except Exception:
            print(log.read_text(encoding="utf-8"), file=sys.stderr)
            raise
    return session


def validate(executable, root):
    first = run_session(executable, root, 1, True)
    second = run_session(executable, root, 2, False)
    assert second > first
    db = root / "measurements.sqlite3"
    assert query(db, "PRAGMA integrity_check") == [("ok",)]
    assert query(db, "PRAGMA foreign_key_check") == []
    assert query(db, "SELECT count(*) FROM sessions") == [(2,)]
    counts = query(db, "SELECT session_id, count(*), min(sample_counter) FROM measurements GROUP BY session_id ORDER BY session_id")
    assert len(counts) == 2 and all(count >= 3 and minimum == 1 for _, count, minimum in counts)
    for session, _, _ in counts:
        energies = query(db, "SELECT energy_kwh FROM measurements WHERE session_id=? ORDER BY sample_counter", (session,))
        assert energies[0][0] == 0.0 and energies[-1][0] > 0.0
        assert all(b[0] >= a[0] for a, b in zip(energies, energies[1:]))
    logs = (root / "runtime.log").read_text(encoding="utf-8")
    assert logs.count("SQLite session opened:") == 2
    assert logs.count("Modbus TCP server stopped") == 2
    assert "[DEBUG] Sample acquired:" in logs
    invalid = root / "invalid.conf"
    invalid.write_text("sample_period_ms=0\n", encoding="utf-8")
    result = subprocess.run([executable, "--config", str(invalid)], capture_output=True, text=True, timeout=5)
    assert result.returncode != 0 and "Invalid sample_period_ms" in result.stderr
    print("[PASS] Configuration, acquisition without client, TCP/database consistency, restart persistence and logging")
    print(f"[PASS] SQLite sessions: {counts}")


if __name__ == "__main__":
    executable = str(Path(sys.argv[1]).resolve())
    if len(sys.argv) == 3:
        root = Path(sys.argv[2]).resolve()
        root.mkdir(parents=True, exist_ok=True)
        if any(root.iterdir()):
            raise RuntimeError("Demo output directory must be empty")
        validate(executable, root)
    else:
        with tempfile.TemporaryDirectory(prefix="energicore-s4-") as temporary:
            validate(executable, Path(temporary))

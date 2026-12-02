import socket
import subprocess
import sys
import time
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'simulation'))
from modbus_client import ModbusTcpClient, read_measurement

def main():
    with socket.socket() as sock:
        sock.bind(('127.0.0.1', 0))
        port = sock.getsockname()[1]
    server = subprocess.Popen([sys.argv[1], str(port)])
    client = None
    try:
        deadline = time.monotonic() + 10
        while time.monotonic() < deadline:
            client = ModbusTcpClient('127.0.0.1', port=port, timeout=1)
            if client.connect():
                break
            client.close()
            time.sleep(0.1)
        else:
            raise RuntimeError('Cannot connect to server')
        first = read_measurement(client)
        time.sleep(3.2)
        second = read_measurement(client)
        assert second['sample_counter'] >= first['sample_counter'] + 2
        assert second['energy_kwh'] > first['energy_kwh']
        for _ in range(100):
            m = read_measurement(client)
            assert abs(m['voltage_v'] * m['current_a'] * m['power_factor'] - m['active_power_w']) < 0.2
            assert m['status'] == 1
    finally:
        if client is not None:
            client.close()
        if server.poll() is None:
            server.terminate()
        try:
            server.wait(timeout=5)
        except subprocess.TimeoutExpired:
            server.kill()
            server.wait()
            raise
        assert server.returncode == 0
    print('[PASS] Concurrent TCP integration')

if __name__ == '__main__':
    main()

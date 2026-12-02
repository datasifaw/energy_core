#!/usr/bin/env python3

"""Validate the EnergiCore server over a real TCP connection."""

import argparse
import socket
import subprocess
import sys
import time
from pathlib import Path

from pymodbus.client import ModbusTcpClient

sys.path.insert(
    0,
    str(Path(__file__).resolve().parents[1] / "simulation"),
)

from modbus_client import read_measurement


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def validate_measurement(measurement):
    require(
        225.0 <= measurement["voltage_v"] <= 235.0,
        "Voltage out of range",
    )

    require(
        4.0 <= measurement["current_a"] <= 6.0,
        "Current out of range",
    )

    require(
        720.0 <= measurement["active_power_w"] <= 1128.0,
        "Power out of range",
    )

    require(
        measurement["power_factor"] == 0.8,
        "Invalid power factor",
    )

    expected_power = (
        measurement["voltage_v"]
        * measurement["current_a"]
        * measurement["power_factor"]
    )

    require(
        abs(
            measurement["active_power_w"] - expected_power
        ) <= 0.2,
        "Invalid decoded active power",
    )

    require(
        measurement["status"] == 1,
        "Invalid measurement status",
    )

    require(
        measurement["energy_kwh"] >= 0,
        "Negative accumulated energy",
    )


def select_port():
    with socket.socket() as sock:
        sock.bind(("127.0.0.1", 0))
        return sock.getsockname()[1]


def main():
    parser = argparse.ArgumentParser()

    parser.add_argument("server")
    parser.add_argument("--port", type=int, default=0)

    args = parser.parse_args()

    port = args.port or select_port()

    server = subprocess.Popen(
        [args.server, str(port)]
    )

    client = ModbusTcpClient(
        "127.0.0.1",
        port=port,
        timeout=3,
    )

    try:
        deadline = time.monotonic() + 10

        while not client.connect():
            require(
                server.poll() is None,
                "Modbus server exited during startup",
            )

            require(
                time.monotonic() < deadline,
                "Modbus server startup timeout",
            )

            time.sleep(0.2)

        print("[PASS] TCP connection")

        first = read_measurement(client)
        validate_measurement(first)

        print("[PASS] Input register reading")
        print("[PASS] Electrical measurement decoding")
        print("[PASS] Active power consistency")
        print(first)

        time.sleep(2.2)

        second = read_measurement(client)
        validate_measurement(second)

        require(
            second["sample_counter"] >
            first["sample_counter"],
            "Sample counter did not advance",
        )

        require(
            second["energy_kwh"] >
            first["energy_kwh"],
            "Energy did not increase",
        )

        print("[PASS] Periodic acquisition")
        print("[PASS] Energy accumulation")
        print(second)

        invalid_address = client.read_input_registers(
            address=100,
            count=1,
            device_id=1,
        )

        require(
            invalid_address.isError(),
            "Invalid address unexpectedly accepted",
        )

        print("[PASS] Invalid address rejected")

        write_response = client.write_register(
            address=0,
            value=123,
            device_id=1,
        )

        require(
            write_response.isError(),
            "Write unexpectedly accepted",
        )

        print("[PASS] Read-only measurement mapping")

        client.close()
        time.sleep(0.3)

        require(
            client.connect(),
            "Client reconnection failed",
        )

        validate_measurement(read_measurement(client))

        print("[PASS] Client reconnection")

    finally:
        client.close()

        if server.poll() is None:
            server.terminate()

        try:
            server.wait(timeout=5)
        except subprocess.TimeoutExpired:
            server.kill()
            server.wait()
            raise RuntimeError("Server shutdown timed out")

    require(
        server.returncode == 0,
        "Server did not shut down normally",
    )

    print("[PASS] Graceful server shutdown")
    print("All Modbus TCP integration checks passed.")

    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except Exception as error:
        print(f"[FAIL] {error}", file=sys.stderr)
        sys.exit(1)

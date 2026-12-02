#!/usr/bin/env python3

"""Read EnergiCore electrical measurements using Modbus TCP."""

import argparse
import json
import sys
import time

from pymodbus.client import ModbusTcpClient


REGISTER_COUNT = 12
DEVICE_ID = 1


def decode_uint32(registers, offset):
    """Decode a high-word-first unsigned 32-bit value."""
    return (
        (registers[offset] << 16)
        | registers[offset + 1]
    )


def decode_measurement(registers):
    """Decode an EnergiCore input-register snapshot."""
    if len(registers) != REGISTER_COUNT:
        raise ValueError("Invalid register count")

    return {
        "voltage_v": decode_uint32(registers, 0) / 100.0,
        "current_a": decode_uint32(registers, 2) / 1000.0,
        "active_power_w": decode_uint32(registers, 4) / 100.0,
        "energy_kwh": decode_uint32(registers, 6) / 1000000.0,
        "power_factor": registers[8] / 1000.0,
        "sample_counter": decode_uint32(registers, 9),
        "status": registers[11],
    }


def read_measurement(client):
    """Request the complete read-only measurement snapshot."""
    response = client.read_input_registers(
        address=0,
        count=REGISTER_COUNT,
        device_id=DEVICE_ID,
    )

    if response.isError():
        raise RuntimeError(f"Modbus request failed: {response}")

    return decode_measurement(response.registers)


def main():
    parser = argparse.ArgumentParser(
        description="EnergiCore Modbus TCP client"
    )

    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=1502)
    parser.add_argument("--samples", type=int, default=10)
    parser.add_argument("--interval", type=float, default=1.0)

    args = parser.parse_args()

    if args.samples < 1 or args.interval < 0:
        parser.error("Invalid sample count or interval")

    client = ModbusTcpClient(
        args.host,
        port=args.port,
        timeout=3,
    )

    try:
        if not client.connect():
            raise ConnectionError("Unable to connect to server")

        for index in range(args.samples):
            measurement = read_measurement(client)

            print(json.dumps(measurement), flush=True)

            if index + 1 < args.samples:
                time.sleep(args.interval)

    except Exception as error:
        print(f"[ERROR] {error}", file=sys.stderr)
        return 1

    finally:
        client.close()

    return 0


if __name__ == "__main__":
    sys.exit(main())

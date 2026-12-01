#!/usr/bin/env python3

"""Validate the complete EnergiCore application output."""

import math
import re
import subprocess
import sys


def require(condition, message):
    """Raise an error when a validation condition fails."""
    if not condition:
        raise RuntimeError(message)


def main():
    if len(sys.argv) != 2:
        print("Usage: test_integration.py <executable>")
        return 1

    executable = sys.argv[1]

    result = subprocess.run(
        [executable],
        capture_output=True,
        text=True,
        timeout=60,
        check=False,
    )

    print(result.stdout)

    require(result.returncode == 0, "Application returned an error")
    require(not result.stderr.strip(), "Unexpected standard error")

    pattern = re.compile(
        r"\[MEASUREMENT (\d+)\] "
        r"Time: ([\d.]+) s \| "
        r"Voltage: ([\d.]+) V \| "
        r"Current: ([\d.]+) A \| "
        r"PF: ([\d.]+) \| "
        r"Active power: ([\d.]+) W \| "
        r"Energy: ([\d.]+) kWh"
    )

    measurements = pattern.findall(result.stdout)

    require(
        len(measurements) == 10,
        "Expected exactly ten electrical measurements",
    )

    previous_time = 0.0
    previous_power = 0.0
    previous_energy = 0.0
    expected_energy = 0.0

    for index, values in enumerate(measurements, start=1):
        sample = int(values[0])

        elapsed, voltage, current, pf, power, energy = map(
            float, values[1:]
        )

        require(sample == index, "Invalid sample sequence")

        require(
            all(
                math.isfinite(value)
                for value in (
                    elapsed,
                    voltage,
                    current,
                    pf,
                    power,
                    energy,
                )
            ),
            "Non-finite measurement value",
        )

        require(225.0 <= voltage <= 235.0, "Voltage out of range")
        require(4.0 <= current <= 6.0, "Current out of range")
        require(abs(pf - 0.8) <= 1e-9, "Invalid power factor")
        require(720.0 <= power <= 1128.0, "Power out of range")

        # Account for the rounded console voltage and current.
        require(
            abs(power - voltage * current * pf) <= 1.1,
            "Inconsistent active power calculation",
        )

        require(
            elapsed >= previous_time,
            "Elapsed time is not monotonic",
        )

        require(
            energy >= previous_energy,
            "Accumulated energy decreased",
        )

        if index == 1:
            require(energy == 0.0, "Initial energy must be zero")
        else:
            delta_time = elapsed - previous_time

            expected_energy += (
                previous_power * delta_time / 3600000.0
            )

            # Console timestamps are rounded to two decimals.
            # Allow for their cumulative rounding uncertainty.
            tolerance = (
                (index - 1) * 1128.0 * 0.01 / 3600000.0
                + 0.000001
                + elapsed * 0.005 / 3600000.0
            )

            require(
                abs(energy - expected_energy) <= tolerance,
                "Inconsistent accumulated energy",
            )

        previous_time = elapsed
        previous_power = power
        previous_energy = energy

    require(
        previous_energy > 0.0,
        "Final energy must be positive",
    )

    require(
        previous_time >= 8.95,
        "Acquisition completed too early",
    )

    total_match = re.search(
        r"Total consumed energy: ([\d.]+) kWh",
        result.stdout,
    )

    require(total_match is not None, "Missing total energy output")

    require(
        abs(float(total_match.group(1)) - previous_energy)
        <= 0.000001,
        "Final energy does not match the last measurement",
    )

    require(
        "[INFO] Application shutting down." in result.stdout,
        "Missing normal shutdown message",
    )

    print("[PASS] Application exit status")
    print("[PASS] Ten electrical measurements")
    print("[PASS] Measurement sequence")
    print("[PASS] Voltage and current ranges")
    print("[PASS] Active power consistency")
    print("[PASS] Monotonic acquisition timestamps")
    print("[PASS] Energy integration consistency")
    print("[PASS] Total energy consistency")
    print("[PASS] Normal application shutdown")

    print("All application integration checks passed.")

    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (RuntimeError, subprocess.TimeoutExpired) as error:
        print(f"[FAIL] {error}", file=sys.stderr)
        sys.exit(1)

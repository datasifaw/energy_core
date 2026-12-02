# EnergiCore - Configuration, Logging and Data Persistence

## Overview

Sprint 4 adds validated runtime configuration, timestamped logging and a local SQLite history to the existing C++17 acquisition and Modbus TCP service.

## Architecture

```mermaid
flowchart TD
    A[Runtime configuration] --> B[Main / Modbus thread]
    A --> C[Acquisition worker]
    C --> D[Virtual sensors and power calculation]
    D --> E[Measurement observer]
    E --> F[(SQLite database)]
    E --> G[Mutex-protected measurement store]
    G --> B
    B <-->|Modbus TCP| H[Python client]
    B --> I[Thread-safe logger]
    E --> I
    I --> J[Console and optional log file]
```

The acquisition observer writes each sample to SQLite before publishing the synchronized snapshot. Modbus reads therefore do not trigger database writes and a connected client is not required for persistence. The database connection is created before the worker starts, used by that worker, and destroyed after it joins. No SQL or logging operations run under the measurement store mutex.

## Dependencies

- C++17, CMake, Ninja, pthreads, libmodbus.
- SQLite development library (`libsqlite3-dev` on Ubuntu).
- SQLite command-line client (`sqlite3`) for inspection.
- Existing GoogleTest, Python/PyModbus and Valgrind validation tooling.

## Runtime configuration

The existing `energicore_modbus [port]` interface is preserved. Without an explicit configuration file the service uses its previous defaults (port 1502, 1-second acquisition, console logging and no persistent files).

Enable persistence explicitly:

```bash
./build/persistence-install/bin/energicore_modbus --config config/energicore.conf
```

The sample file enables both SQLite and file logging. Configuration is read at startup; changing it requires restarting this application, not Linux. Relative paths are resolved from the process working directory.

| Key | Default without file | Allowed values |
|---|---|---|
| `port` | 1502 | 1024-65535 |
| `sample_period_ms` | 1000 | 10-60000 |
| `log_level` | info | debug, info, warning, error |
| `log_path` | disabled | File path or disabled |
| `database_path` | disabled | File path or disabled |

Blank lines and full-line `#` comments are supported. Unknown keys, duplicates, malformed values and conflicting output paths are rejected. The server still binds only to `127.0.0.1`, preserving the existing register map and device ID.

## Logging

Log records contain an ISO 8601 UTC timestamp, severity and message. A mutex serializes writes from the acquisition and communication threads. Logs are flushed after each record. File logging appends to the configured path; missing parent directories are created. Debug logging includes sample counters. Error output is sent to standard error. The log file is not rotated automatically.

## SQLite schema

```mermaid
erDiagram
    SESSIONS ||--o{ MEASUREMENTS : contains
    SESSIONS {
        INTEGER id PK
        INTEGER started_at_ms
    }
    MEASUREMENTS {
        INTEGER session_id PK, FK
        INTEGER sample_counter PK
        INTEGER timestamp_ms
        REAL voltage_v
        REAL current_a
        REAL active_power_w
        REAL energy_kwh
        REAL power_factor
    }
```

Timestamps are Unix epoch milliseconds (UTC). Each startup creates a new session. The composite primary key distinguishes repeated sample counters across restarts. Earlier measurements remain available, but energy totals are per session, not a restored lifetime counter.

Prepared statements bind all measurement values. Foreign keys, WAL mode (where supported), full synchronous mode and a one-second busy timeout are requested. Each insert is an independent transaction. The database writer reports errors; an acquisition persistence failure stops the service with a nonzero exit rather than silently publishing unsaved samples.

Inspect saved data after starting the configured service:

```bash
sqlite3 -header -column data/energicore.sqlite3 \
  'SELECT session_id,sample_counter,voltage_v,current_a,active_power_w,energy_kwh FROM measurements ORDER BY session_id DESC,sample_counter DESC LIMIT 10;'

tail -n 20 logs/energicore.log
```

Stop the foreground service with Ctrl+C. Runtime files under `data/` and `logs/` are excluded from Git.

## Validation

- All previous application, Modbus and concurrency tests.
- Configuration defaults, invalid values and path collisions.
- Log severity filtering, append behavior and concurrent writes.
- SQLite insert, validation, duplicate handling and session persistence.
- Acquisition observer persistence and failure handling.
- TCP integration against a configured server, including database writes without a client, Modbus/database consistency, restart history and database integrity.
- Debug/Release CTest, Memcheck of new unit tests, production build and installed-server integration.

## Limitations

- The SQLite write and optional log flush are synchronous in the acquisition worker; storage latency can delay subsequent acquisition. No hard real-time guarantee or asynchronous persistence queue is provided.
- Database history and log files grow until an operator applies retention or rotation.
- Energy and sample counters reset per session. No lifetime energy recovery, database schema migration framework or remote authentication is provided.
- One active Modbus client at a time; loopback-only communication.
- SQLite is currently required at build time, even when runtime persistence is disabled.
- The configuration file is loaded once, not hot-reloaded.

Sprint 5 will integrate the service with embedded Linux and systemd.

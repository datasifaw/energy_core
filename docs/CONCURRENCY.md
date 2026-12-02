# EnergiCore - Multithreading and Concurrency

## Architecture

```mermaid
flowchart TD
    A[Acquisition worker] --> B[Virtual sensors]
    B --> C[Power and energy calculation]
    C --> D[Mutex-protected measurement store]
    D --> E[Main / Modbus communication thread]
    E <-->|Modbus TCP| F[Python client]
    G[Shutdown signal] --> E
    E --> H[Notify worker and join]
```

The acquisition worker samples electrical measurements every second using a monotonic clock. The main thread owns the Modbus context and reads a complete snapshot for each request. Register encoding and network operations occur outside the measurement mutex.

## Synchronization

| Primitive | Responsibility |
|---|---|
| std::thread | Acquisition worker |
| std::mutex | Protect complete snapshots and lifecycle |
| std::lock_guard | Scoped locking |
| std::unique_lock | Condition variable waiting |
| std::atomic | Worker state and failure indicators |
| std::condition_variable | Initial sample and shutdown notification |

## Shutdown

SIGINT and SIGTERM are handled in the main thread. The worker inherits a signal mask blocking these signals. Shutdown notifies the waiting worker and joins it before shared resources are destroyed.

## Validation

Debug and Release CTest suites, repeated concurrency tests, Memcheck and Helgrind snapshot stress tests, and a production installation are performed by the sprint script.

## Limitations

One active TCP client at a time; loopback-only service; no hard real-time guarantees; energy and sample counters reset on restart. Network shutdown latency depends on socket operations. Persistent configuration, logging and storage are deferred to Sprint 4.

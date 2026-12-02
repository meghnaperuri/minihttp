# MiniHTTP
A local HTTP/1.x learning server written in C with POSIX TCP sockets, four worker threads, a bounded connection queue and fixed static-file routes.

## Build and run
Requires CMake, a C compiler, POSIX threads and Python 3 for tests.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
python3 tests/test_server.py ./build/minihttp
./build/minihttp 8080
```
Run from the repository root. Open http://localhost:8080 or use `curl http://localhost:8080/health`. Stop with Ctrl+C.

## Architecture
TCP listener -> bounded queue -> worker pool -> request parser -> route handler -> HTTP response.
Supports GET and HEAD, fixed static HTML and JSON health routes, bounded headers, socket timeouts and error responses. Unknown paths are rejected; arbitrary filesystem paths are never opened. Queue overflow closes the connection.

## Scope
Educational, loopback-only server. No TLS, authentication, persistent connections, full HTTP compliance or production hardening. Socket timeouts are per operation, not absolute request deadlines. CI builds and runs integration tests on Linux and macOS.

## Optional benchmark
With the server running, use `ab -n 1000 -c 8 http://127.0.0.1:8080/health` if ApacheBench is installed. Report actual measured results, not assumed throughput.

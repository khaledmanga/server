# Build the server library

`server_core` is built as a separate static library and can be installed as a
CMake package:

```sh
cmake -S . -B build -DSERVER_BUILD_TESTS=OFF -DCMAKE_INSTALL_PREFIX=/path/to/install
cmake --build build
cmake --install build
```

Use it from another CMake project with:

```cmake
find_package(Server CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE Server::core)
```

Set `CMAKE_PREFIX_PATH` to the installation prefix when configuring the
consumer. Public server headers are available under `server/`.

## 1. Core Networking

Fundamentals of TCP networking and event-driven I/O.

- [X] TCP connection lifecycle
- [X] Socket creation and configuration
- [X] Non-blocking sockets
- [X] I/O multiplexing with `epoll`
- [X] Event-driven architecture ( basic )
- [X] Event loop implementation
- [X] Connection management
- [X] Socket error handling

## 2. HTTP Protocol

Implementing HTTP/1.1 protocol features and request/response processing.

- [ ] HTTP/1.1 request parser
- [ ] HTTP request and response serialization
- [ ] HTTP methods and status codes
- [ ] Header parsing and validation
- [X] Keep-Alive connections ( basic )
- [X] HTTP pipelining
- [ ] Chunked Transfer Encoding
- [ ] Content-Length handling
- [ ] HTTP error handling

## 3. Concurrency & Performance

Improving request processing throughput and resource utilization.

- [X] Thread pool implementation
- [ ] Asynchronous request processing
- [ ] Task queue management
-   [X] Basic
-   [ ] Boundary Queue
- [ ] Backpressure handling
- [ ] Memory allocation optimization
- [ ] Lock contention analysis
- [ ] Thread synchronization
- [ ] Race condition prevention

## 4. Production Engineering

Making the server reliable, observable, configurable, and resilient.

- [ ] Graceful shutdown
- [ ] Structured logging
- [ ] Metrics collection
- [ ] Connection and request timeouts
- [ ] Configuration management
- [ ] Error recovery
- [ ] Resource cleanup
- [ ] Connection pooling for outbound services

## 5. Benchmarking & Optimization

Measuring performance, identifying bottlenecks, and validating server stability.

- [ ] Load testing with `wrk`
- [ ] Load testing with `k6`
- [ ] Requests per second (RPS)
- [ ] Latency percentiles (`p50`, `p95`, `p99`)
- [ ] CPU profiling
- [ ] Memory profiling
- [ ] Stress testing
- [ ] Performance bottleneck analysis
- [ ] Benchmarking before and after optimization

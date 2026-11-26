#ifndef SERVER_HPP
#define SERVER_HPP

#include "connection/connection.hpp"
#include "include/error/error.hpp"
#include "router/router.hpp"
#include "logger/logger.hpp"
#include "thread_pool/thread_pool.hpp"
#include <arpa/inet.h>
#include <memory>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <vector>
#include <fcntl.h>
#include <sys/epoll.h>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <mutex>
#include <unordered_map>

class Server {
public:
  int port;
  int server_fd;
  int running_event_loop;
  int epoll_fd;
  std::unordered_map<int, std::shared_ptr<Connection>> connections;
  std::mutex connections_mutex;
  Router router;
  Logger logger;
  ThreadPool thread_pool{4};

  Server(int port);
  ~Server();

  void create_socket();
  void bind_socket();
  void listen_socket();
  void handle_connections();
  void accept_connection();
  void run();
  void use(const Router &router);
  void use(const Logger &logger);
};

#endif
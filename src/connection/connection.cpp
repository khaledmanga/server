#include "connection.hpp"

#include "parser_http/parser_http.hpp"

#include <cerrno>
#include <string>
#include <unistd.h>

Connection::Connection(int socket_fd, const Router &router, const Logger &logger)
    : response(StatusLine("HTTP/1.1", 200, "OK"), Header{}, Body{}), socket_fd(socket_fd), router(router), logger(logger), should_close(false) {}

Connection::~Connection() {
  if (socket_fd != -1) {
    close(socket_fd);
  }
}

void Connection::handle_read() {
  if (socket_fd == -1) {
    return;
  }

  char buffer[1024];
  while (socket_fd != -1) {
    HttpParserState parser_state;
    while (true) {
      this->request = Request{};
      parser_state = HttpParserState::START;
      parse_http_request(parser_state, this->read_buffer, this->request);

      if (parser_state == HttpParserState::COMPLETE) {
        break;
      }

      if (parser_state == HttpParserState::ERROR) {
        server_error::perror(server_error::Error{server_error::ErrorCode::INVALID_REQUEST, "Invalid HTTP request", 0});
        close(socket_fd);
        socket_fd = -1;
        return;
      }

      const ssize_t bytes_read = read(socket_fd, buffer, sizeof(buffer));
      if (bytes_read < 0 && errno == EINTR) {
        continue;
      }
      if (bytes_read < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
        return;
      }
      if (bytes_read < 0) {
        server_error::perror(server_error::Error{server_error::ErrorCode::READ_FAILED, "Failed to read from socket", errno});
        close(socket_fd);
        socket_fd = -1;
        return;
      }
      if (bytes_read == 0) {
        close(socket_fd);
        socket_fd = -1;
        return;
      }

      this->read_buffer.append(buffer, static_cast<size_t>(bytes_read));
    }

    const size_t header_end = this->read_buffer.find("\r\n\r\n");
    const size_t consumed = header_end + 4 + this->request.body.content.size();
    this->read_buffer.erase(0, consumed);

    this->response = Response(StatusLine("HTTP/1.1", 200, "OK"), Header{}, Body{});
    should_close = this->request.header.connection.find("close") != std::string::npos;
    this->logger.INFO(request.request_line.path);

    HTTP_METHOD method = from_string(this->request.request_line.method);
    Handler handler;
    Route *route = this->router.match(this->request.request_line.path, method, handler);
    if (route != nullptr) {
      route->handler(this->request, this->response);
      if (should_close) {
        this->response.header.connection = "close";
      }
      this->write_buffer = this->response.serialize();
    } else {
      if (should_close) {
        this->response.header.connection = "close";
      }
      this->write_buffer = this->response.not_found();
    }

    this->handle_write();
    if (socket_fd == -1 || !write_buffer.empty() || should_close || read_buffer.empty()) {
      return;
    }
  }
}

void Connection::handle_write() {
  if (socket_fd == -1) {
    return;
  }

  size_t total_written = 0;
  size_t buffer_size = write_buffer.size();

  while (total_written < buffer_size) {
    ssize_t bytes_written = write(socket_fd, write_buffer.c_str() + total_written, buffer_size - total_written);

    if (bytes_written < 0) {
      if (errno == EINTR) {
        continue;
      }
      if (errno == EAGAIN || errno == EWOULDBLOCK) {
        break;
      }

      server_error::perror(server_error::Error{server_error::ErrorCode::WRITE_FAILED, "Failed to write to socket", errno});
      close(socket_fd);
      socket_fd = -1;
      return;
    }

    if (bytes_written == 0) {
      break;
    }

    total_written += bytes_written;
  }

  if (total_written > 0) {
    write_buffer.erase(0, total_written);
  }

  if (write_buffer.empty() && should_close) {
    close(socket_fd);
    socket_fd = -1;
  }
}

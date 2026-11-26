#include "connection/connection.hpp"

#include <gtest/gtest.h>

#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>

#include <string>

TEST(ConnectionTest, ClosesAfterTheEntireResponseIsWritten) {
  int sockets[2];
  ASSERT_EQ(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets), 0);

  int send_buffer_size = 1024;
  ASSERT_EQ(setsockopt(sockets[0], SOL_SOCKET, SO_SNDBUF, &send_buffer_size, sizeof(send_buffer_size)), 0);
  const int flags = fcntl(sockets[0], F_GETFL, 0);
  ASSERT_GE(flags, 0);
  ASSERT_EQ(fcntl(sockets[0], F_SETFL, flags | O_NONBLOCK), 0);

  Router router;
  Logger logger;
  const std::string body(1024 * 1024, 'x');
  router.GET("/", [&body](Request &, Response &response) {
    response.body.content = body;
  });
  Connection connection(sockets[0], router, logger);

  const std::string request = "GET / HTTP/1.1\r\nConnection: keep-alive, close\r\n\r\n";
  ASSERT_EQ(write(sockets[1], request.data(), request.size()), static_cast<ssize_t>(request.size()));

  connection.handle_read();

  ASSERT_NE(connection.socket_fd, -1);
  ASSERT_FALSE(connection.write_buffer.empty());

  std::string response;
  char buffer[8192];
  while (connection.socket_fd != -1) {
    const ssize_t bytes_read = read(sockets[1], buffer, sizeof(buffer));
    ASSERT_GT(bytes_read, 0);
    response.append(buffer, static_cast<size_t>(bytes_read));
    connection.handle_write();
  }

  ssize_t bytes_read;
  while ((bytes_read = read(sockets[1], buffer, sizeof(buffer))) > 0) {
    response.append(buffer, static_cast<size_t>(bytes_read));
  }
  EXPECT_EQ(bytes_read, 0);
  EXPECT_NE(response.find("Connection: close\r\n"), std::string::npos);
  EXPECT_NE(response.find(body), std::string::npos);

  close(sockets[1]);
}

TEST(ConnectionTest, ProcessesPipelinedRequestsWithoutDroppingTrailingBytes) {
  int sockets[2];
  ASSERT_EQ(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets), 0);

  Router router;
  Logger logger;
  int first_request_count = 0;
  int second_request_count = 0;
  router.POST("/first", [&first_request_count](Request &request, Response &response) {
    EXPECT_EQ(request.body.content, "data");
    ++first_request_count;
    response.body.content = "first-response";
  });
  router.GET("/second", [&second_request_count](Request &, Response &response) {
    ++second_request_count;
    response.body.content = "second-response";
  });

  Connection connection(sockets[0], router, logger);
  connection.read_buffer =
      "POST /first HTTP/1.1\r\nContent-Length: 4\r\n\r\ndata"
      "GET /second HTTP/1.1\r\nHost: localhost\r\n\r\n";

  connection.handle_read();

  EXPECT_EQ(first_request_count, 1);
  EXPECT_EQ(second_request_count, 1);
  EXPECT_TRUE(connection.read_buffer.empty());

  char buffer[1024];
  const ssize_t bytes_read = read(sockets[1], buffer, sizeof(buffer));
  ASSERT_GT(bytes_read, 0);
  const std::string responses(buffer, static_cast<size_t>(bytes_read));
  EXPECT_NE(responses.find("first-response"), std::string::npos);
  EXPECT_NE(responses.find("second-response"), std::string::npos);

  close(sockets[1]);
}

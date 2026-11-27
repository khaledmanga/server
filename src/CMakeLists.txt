include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
find_package(Threads REQUIRED)

file(GLOB_RECURSE SERVER_CORE_SOURCES CONFIGURE_DEPENDS "*.cpp")
list(FILTER SERVER_CORE_SOURCES EXCLUDE REGEX "/main\\.cpp$")

add_library(server_core STATIC ${SERVER_CORE_SOURCES})
add_library(Server::core ALIAS server_core)
set_target_properties(server_core PROPERTIES
  EXPORT_NAME core
  POSITION_INDEPENDENT_CODE ON
)
target_compile_features(server_core PUBLIC cxx_std_17)
target_include_directories(server_core PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_link_libraries(server_core PUBLIC Threads::Threads)

option(SERVER_BUILD_EXECUTABLE "Build the server executable" ON)
if(SERVER_BUILD_EXECUTABLE)
  add_executable(server_bin main.cpp)
  target_link_libraries(server_bin PRIVATE server_core)
endif()

install(TARGETS server_core
  EXPORT ServerTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/"
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
  FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp"
)
install(EXPORT ServerTargets
  FILE ServerTargets.cmake
  NAMESPACE Server::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Server
)
if(SERVER_BUILD_EXECUTABLE)
  install(TARGETS server_bin RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()

configure_package_config_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/../cmake/ServerConfig.cmake.in"
  "${CMAKE_CURRENT_BINARY_DIR}/ServerConfig.cmake"
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Server
)
write_basic_package_version_file(
  "${CMAKE_CURRENT_BINARY_DIR}/ServerConfigVersion.cmake"
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMajorVersion
)
install(FILES
  "${CMAKE_CURRENT_BINARY_DIR}/ServerConfig.cmake"
  "${CMAKE_CURRENT_BINARY_DIR}/ServerConfigVersion.cmake"
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Server
)

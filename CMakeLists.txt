cmake_minimum_required(VERSION 3.5)

project(untitled2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(untitled2 main.cpp
    network/log/logger.h
    network/log/logger.cpp
    network/poller.h
    network/poller.cpp
    network/channel.h
    network/channel.cpp
    network/eventloop.h
    network/eventloop.cpp
    network/buffer.h
    network/buffer.cpp
    network/socket.h
    network/socket.cpp
    network/tcp_connection.h
    network/tcp_connection.cpp
    network/tcp_server.h
    network/tcp_server.cpp
)

include(GNUInstallDirs)
install(TARGETS untitled2
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

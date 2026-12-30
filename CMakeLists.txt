cmake_minimum_required(VERSION 3.20)
project(tiny_rest LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(simp_rest STATIC src/simp-rest.cpp src/http.cpp src/tcp.cpp src/udp.cpp src/json.cpp)
target_include_directories(simp_rest PUBLIC src)
target_compile_features(simp_rest PUBLIC cxx_std_23)

add_executable(tiny_rest tests/main.cpp)
target_compile_features(tiny_rest PRIVATE cxx_std_23)
target_link_libraries(tiny_rest PRIVATE simp_rest)

add_executable(socket_test tests/socket.cpp)
target_compile_features(socket_test PRIVATE cxx_std_23)
target_link_libraries(socket_test PRIVATE simp_rest)

add_executable(map_test tests/ordered_map_test.cpp)
target_compile_features(map_test PRIVATE cxx_std_23)
target_link_libraries(map_test PRIVATE simp_rest)

add_executable(json_test tests/json_test.cpp)
target_compile_features(json_test PRIVATE cxx_std_23)
target_link_libraries(json_test PRIVATE simp_rest)

add_executable(http_test tests/http.cpp)
target_compile_features(http_test PRIVATE cxx_std_23)
target_link_libraries(http_test PRIVATE simp_rest)

add_executable(http_server_test tests/http_server.cpp)
target_compile_features(http_server_test PRIVATE cxx_std_23)
target_link_libraries(http_server_test PRIVATE simp_rest)
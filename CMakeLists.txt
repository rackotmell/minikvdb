cmake_minimum_required(VERSION 3.20)

project(minikvdb VERSION 0.1.0 LANGUAGES CXX)

option(ENABLE_TESTS "Build with tests" ON)

find_package(Boost CONFIG REQUIRED
    COMPONENTS
        asio
        filesystem
        chrono
        headers
        system
        thread
        serialization
        program_options
)

add_library(minikvdb_lib OBJECT
    src/value.cpp
    src/storage.cpp
    src/serializer.cpp
    src/repository.cpp
    src/repl.cpp
    src/server.cpp
)

target_compile_features(minikvdb_lib PUBLIC cxx_std_20)
target_compile_options(minikvdb_lib PRIVATE -Wall -Wextra -Wpedantic -Werror -std=gnu++20)
target_include_directories(minikvdb_lib PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(minikvdb_lib PUBLIC
    Boost::asio
    Boost::filesystem
    Boost::chrono
    Boost::headers
    Boost::system
    Boost::thread
    Boost::serialization
    Boost::program_options
)

add_executable(minikvdb
    src/main.cpp
)

target_link_libraries(minikvdb PRIVATE minikvdb_lib)

if(ENABLE_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

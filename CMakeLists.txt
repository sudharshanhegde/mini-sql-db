cmake_minimum_required(VERSION 3.10)
project(mini_sql_db LANGUAGES CXX)

# Require C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Enable threading support
set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

# Include directory for headers
include_directories(include)

# Collect all .cpp files in src/
file(GLOB SOURCES "src/*.cpp")

# Build the executable
add_executable(mini-sql-db ${SOURCES})

# Link pthread library for threading support
target_link_libraries(mini-sql-db PRIVATE Threads::Threads)

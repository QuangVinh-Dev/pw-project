cmake_minimum_required(VERSION 3.10)
project(pw VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(pw src/main.cpp)

if(WIN32)
    target_link_libraries(pw PRIVATE bcrypt)
else()
    target_link_libraries(pw PRIVATE m)
endif()

if(MSVC)
    target_compile_options(pw PRIVATE /W4 /utf-8)
else()
    target_compile_options(pw PRIVATE -Wall -Wextra -O2)
endif()

install(TARGETS pw RUNTIME DESTINATION bin)

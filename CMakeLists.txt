cmake_minimum_required(VERSION 3.10)
project(pw LANGUAGES CXX VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── Shared library ──────────────────────────────────────
add_library(pw_core SHARED src/pw_core.cpp)
target_include_directories(pw_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
set_target_properties(pw_core PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
    OUTPUT_NAME pw         # → libpw.so.1.0.0 (không phải libpw_core.so)
)

# ── CLI executable ──────────────────────────────────────
add_executable(pw src/main.cpp)
target_link_libraries(pw PRIVATE pw_core)

# ── Platform linking ────────────────────────────────────
if(WIN32)
    target_link_libraries(pw_core PRIVATE bcrypt)
else()
    target_link_libraries(pw_core PRIVATE m)
endif()

# ── Compiler flags ──────────────────────────────────────
target_compile_options(pw_core PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /utf-8>
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -O2>
)
target_compile_options(pw PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /utf-8>
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -O2>
)

# ── Install ─────────────────────────────────────────────
include(GNUInstallDirs)
install(TARGETS pw pw_core
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
install(FILES include/pw.h DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
cmake_minimum_required (VERSION 3.21)
project (MIMUW-PTHREADS C)

set(CMAKE_CXX_STANDARD "17")
set(CMAKE_C_STANDARD "17")
set(CMAKE_C_EXTENSIONS ON)  # -std=gnu17 rather than -std=c17.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)  # For clang-tidy.
set(CMAKE_C_FLAGS "-g -Wall -Wextra -Wno-sign-compare -Wno-unused-parameter -pthread -fsanitize=thread -fsanitize=undefined")

set(THREADS_PREFER_PTHREAD_FLAG TRUE)
find_package(Threads REQUIRED)


add_library(err err.c)

add_library(encoder_buffer encoder_buffer.c)
target_link_libraries(encoder_buffer err)

add_library(executor executor.c)
target_link_libraries(executor encoder_buffer err Threads::Threads)

enable_testing()
add_subdirectory(tests)

# Run snapshot.py on every build.
add_custom_target(snapshot
                  ALL
                  WORKING_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}
                  COMMAND python3 -B snapshot.py)

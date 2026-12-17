include_directories(${PROJECT_SOURCE_DIR})  # Library headers are in the repo root.

add_executable(main main.c)
target_link_libraries(main executor err Threads::Threads)

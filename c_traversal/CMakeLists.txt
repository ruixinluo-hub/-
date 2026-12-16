cmake_minimum_required(VERSION 3.16)
project(c_traversal LANGUAGES C)

add_library(c_traversal_data STATIC mat_graph.c)
add_library(c_bfs STATIC bfs/bfs.c)
add_library(c_dfs STATIC dfs/dfs.c)

target_include_directories(c_traversal_data PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_include_directories(c_bfs PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}"
                                "${CMAKE_CURRENT_SOURCE_DIR}/bfs")
target_include_directories(c_dfs PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}"
                                "${CMAKE_CURRENT_SOURCE_DIR}/dfs")
target_link_libraries(c_bfs PUBLIC c_traversal_data)
target_link_libraries(c_dfs PUBLIC c_traversal_data)

foreach(library c_traversal_data c_bfs c_dfs)
    target_compile_features(${library} PRIVATE c_std_11)
    if(MSVC)
        target_compile_options(${library} PRIVATE /utf-8 /W4)
    endif()
endforeach()

# 主工程 add_subdirectory(c_traversal) 时只引入库，不引入演示和测试的 main。
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    enable_testing()
    add_executable(traversal_demo demo.c)
    add_executable(traversal_tests tests.c)
    foreach(target traversal_demo traversal_tests)
        target_link_libraries(${target} PRIVATE c_bfs c_dfs)
        target_compile_features(${target} PRIVATE c_std_11)
        if(MSVC)
            target_compile_options(${target} PRIVATE /utf-8 /W4)
        endif()
    endforeach()
    add_test(NAME traversal_unit COMMAND traversal_tests)
endif()

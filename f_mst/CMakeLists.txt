cmake_minimum_required(VERSION 3.16)
project(f_mst LANGUAGES C)

add_library(f_mst STATIC kruskal.c)
target_include_directories(f_mst PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(f_mst PRIVATE c_std_11)

if(MSVC)
    target_compile_options(f_mst PRIVATE /utf-8 /W4)
endif()

# 主工程 add_subdirectory(f_mst) 时不引入额外 main 函数。
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    enable_testing()
    add_executable(mst_demo demo.c)
    add_executable(mst_tests tests.c)
    foreach(target mst_demo mst_tests)
        target_link_libraries(${target} PRIVATE f_mst)
        target_compile_features(${target} PRIVATE c_std_11)
        if(MSVC)
            target_compile_options(${target} PRIVATE /utf-8 /W4)
            target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS)
        endif()
    endforeach()
    add_test(NAME kruskal_unit COMMAND mst_tests)
    set(samples "${CMAKE_CURRENT_SOURCE_DIR}/samples")
    add_test(NAME teacher_34 COMMAND mst_demo "${samples}/page34.txt")
    set_tests_properties(teacher_34 PROPERTIES PASS_REGULAR_EXPRESSION
        "选边顺序 [(]3,4[)] -> [(]1,4[)] -> [(]2,4[)].*20 [+] 25 [+] 30 = 75")
    add_test(NAME teacher_39 COMMAND mst_demo "${samples}/page39.txt")
    set_tests_properties(teacher_39 PROPERTIES PASS_REGULAR_EXPRESSION
        "此图为有向图，没有最小生成树")
    add_test(NAME cycle COMMAND mst_demo --trace "${samples}/cycle.txt")
    set_tests_properties(cycle PROPERTIES PASS_REGULAR_EXPRESSION "成环，跳过 [(]1,3[)].*1 [+] 2 [+] 4 = 7")
    add_test(NAME reload COMMAND mst_demo "${samples}/page34.txt"
        "${samples}/single.txt" "${samples}/disconnected.txt" "${samples}/page34.txt")
    set_tests_properties(reload PROPERTIES PASS_REGULAR_EXPRESSION
        "75.*无需选边.*总代价 0.*该无向图不连通.*75")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/incomplete.txt" "2 0 4 4")
    add_test(NAME incomplete COMMAND mst_demo "${CMAKE_CURRENT_BINARY_DIR}/incomplete.txt")
    set_tests_properties(incomplete PROPERTIES WILL_FAIL TRUE)
endif()

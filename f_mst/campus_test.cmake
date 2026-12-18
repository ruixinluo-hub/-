# 起点改变应影响遍历，不能改变 Kruskal。直接运行总演示，避免复制地图。
foreach(start 1 2 3 4 5 6 7)
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/campus-input.txt" "${start}\n")
    execute_process(COMMAND "${PROGRAM}"
        INPUT_FILE "${CMAKE_CURRENT_BINARY_DIR}/campus-input.txt"
        OUTPUT_VARIABLE out RESULT_VARIABLE code ENCODING UTF-8)
    string(REGEX MATCHALL "此图为有向图，没有最小生成树" messages "${out}")
    list(LENGTH messages count)
    string(REGEX MATCHALL "Kruskal 总代价" totals "${out}")
    list(LENGTH totals trees)
    set(visits "BFS 访问顺序: ${start} .*DFS 访问顺序: ${start}")
    string(CONCAT expected
        "无向图 .*${visits}.*Kruskal .*6 条"
        ".*[(]5,6[)]  权值 98.*[(]5,7[)]  权值 148"
        ".*[(]2,3[)]  权值 265.*[(]2,4[)]  权值 265"
        ".*[(]2,7[)]  权值 328.*[(]1,2[)]  权值 554"
        ".*Kruskal 总代价：1658.*有向图 .*${visits}.*此图为有向图，没有最小生成树")
    if(NOT code EQUAL 0 OR NOT count EQUAL 1 OR NOT trees EQUAL 1 OR
       NOT out MATCHES "${expected}")
        message(FATAL_ERROR "起点 ${start} 的总演示结果不符合预期\n${out}")
    endif()
endforeach()

add_library(core_lib STATIC
    graph.cpp
    graph_algorithms.cpp
    graph_generators.cpp
    graph_loader.cpp
    layouts/layout.cpp
    layouts/eades.cpp
    layouts/fruchterman_reingold.cpp
    layouts/harell_koren.cpp
    layouts/kamada_kawai.cpp
    layouts/walshaw.cpp
)
target_include_directories(core_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(core_lib PUBLIC cxx_std_23)
target_compile_options(core_lib PRIVATE ${graph_warnings})

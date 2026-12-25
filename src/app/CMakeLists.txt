add_executable(graph-layout
    main.cpp
    graph_actions.cpp
    input.cpp
    render.cpp
    ui.cpp
)
target_compile_options(graph-layout PRIVATE ${graph_warnings})
target_link_libraries(graph-layout PRIVATE core_lib glad OpenGL::GL glfw imgui)
set_target_properties(graph-layout PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")

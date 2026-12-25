add_library(glad STATIC glad/src/glad.c)
target_include_directories(glad PUBLIC glad/include)
target_link_libraries(glad PRIVATE ${CMAKE_DL_LIBS})

add_library(imgui STATIC
    imgui/imgui.cpp
    imgui/imgui_draw.cpp
    imgui/imgui_tables.cpp
    imgui/imgui_widgets.cpp
    imgui/backends/imgui_impl_glfw.cpp
    imgui/backends/imgui_impl_opengl3.cpp
    imgui/misc/cpp/imgui_stdlib.cpp
)
target_include_directories(imgui PUBLIC
    imgui
    imgui/backends
    imgui/misc/cpp
)
target_link_libraries(imgui PRIVATE glfw ${CMAKE_DL_LIBS})

cmake_minimum_required(VERSION 3.16)
project(Launcher_The_Wall_2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(Launcher_The_Wall_2.0 WIN32
    main.cpp ui.cpp updater.cpp injector.cpp
)

target_link_libraries(Launcher_The_Wall_2.0 PRIVATE
    winhttp urlmon psapi shlwapi bcrypt d3d11
)

target_compile_definitions(Launcher_The_Wall_2.0 PRIVATE
    UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX
)

find_package(imgui CONFIG REQUIRED)
target_link_libraries(Launcher_The_Wall_2.0 PRIVATE imgui::imgui)

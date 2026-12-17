cmake_minimum_required(VERSION 3.24)
project(scrum_board LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)

include(FetchContent)
FetchContent_Declare(ftxui
    URL https://github.com/ArthurSonzogni/FTXUI/releases/download/v7.0.3/ftxui-amalgamated.zip
)
FetchContent_MakeAvailable(ftxui)
FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
)
FetchContent_MakeAvailable(googletest)
FetchContent_Declare(json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
)
FetchContent_MakeAvailable(json)

include_directories(include)
add_executable(scrum_board src/main.cpp src/BoardFiles.cpp src/ScrumBoard.cpp ${ftxui_SOURCE_DIR}/ftxui.cpp)
target_include_directories(scrum_board PRIVATE ${ftxui_SOURCE_DIR})
target_compile_definitions(scrum_board PRIVATE UNICODE NOMINMAX)
target_link_libraries(scrum_board PRIVATE nlohmann_json::nlohmann_json)

enable_testing()
add_executable(tests tests/tests.cpp src/ScrumBoard.cpp)
target_link_libraries(tests PRIVATE gtest_main gtest nlohmann_json::nlohmann_json)
include(GoogleTest)
gtest_discover_tests(tests)

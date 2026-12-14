cmake_minimum_required(VERSION 3.24)
project(NextBaseManager VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
if(WIN32)
  set(CMAKE_WIN32_EXECUTABLE ON)
endif()
find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Sql)
find_package(yaml-cpp CONFIG REQUIRED)
qt_standard_project_setup()
add_executable(NextBaseManager
  src/app/main.cpp src/ui/MainWindow.cpp src/ui/MainWindow.h
  src/yaml/YamlEngine.cpp src/yaml/YamlEngine.h
  src/database/Database.cpp src/database/Database.h
  src/core/Types.h resources/resources.qrc)
target_link_libraries(NextBaseManager PRIVATE Qt6::Widgets Qt6::Sql yaml-cpp::yaml-cpp)
target_include_directories(NextBaseManager PRIVATE src)
if(MSVC)
  target_compile_options(NextBaseManager PRIVATE /W4 /permissive- /utf-8)
endif()
install(TARGETS NextBaseManager RUNTIME DESTINATION .)

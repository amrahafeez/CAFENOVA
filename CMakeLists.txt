cmake_minimum_required(VERSION 3.21)
project(CAFENOVA LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql Svg)
qt_standard_project_setup()

# The program.
qt_add_executable(CAFENOVA WIN32 main.cpp cafe.cpp database.cpp widgets.cpp screens.cpp)
target_link_libraries(CAFENOVA PRIVATE Qt6::Widgets Qt6::Sql Qt6::Svg)
file(GLOB PICTURES RELATIVE "${CMAKE_SOURCE_DIR}" icons/*.svg icons/food/*.svg)
qt_add_resources(CAFENOVA icons PREFIX "/" FILES ${PICTURES})

# The tests. Run them with:  ctest --test-dir build --output-on-failure
enable_testing()
add_executable(tests tests.cpp cafe.cpp database.cpp)
target_link_libraries(tests PRIVATE Qt6::Core Qt6::Sql)
set(CAFENOVA_SERVER "localhost" CACHE STRING "SQL Server used by the tests")
add_test(NAME all COMMAND tests "${CAFENOVA_SERVER}" "${CMAKE_SOURCE_DIR}")

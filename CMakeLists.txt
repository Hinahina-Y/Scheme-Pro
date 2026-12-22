cmake_minimum_required(VERSION 4.1.2)
project(Scheme_Pro LANGUAGES CXX)

# TODO Subtask 0: configure C++23, libraries, include paths and the executable.
set(CMAKE_CXX_STANDARD 23)

add_library(UTILITY 
        src/Exception.cpp
        src/Frame.cpp
        src/Datum.cpp
        src/Formal.cpp
        src/Utility.cpp
        src/Primitive.cpp)
target_include_directories(UTILITY PUBLIC include)

add_library(SCHEME_LIB 
        src/Reader.cpp
        src/Analyzer.cpp
        src/Evaluator.cpp
        src/Marco.cpp
        src/Expander.cpp)
target_link_libraries(SCHEME_LIB PUBLIC UTILITY)

add_executable(SCHEME_INT src/main.cpp)
target_link_libraries(SCHEME_INT PRIVATE SCHEME_LIB)

add_executable(code src/oj_main.cpp)
target_link_libraries(code PRIVATE SCHEME_LIB)

set_target_properties(code PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR})

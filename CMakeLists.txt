cmake_minimum_required(VERSION 3.20)

project(Strata
    VERSION 0.1.0
    LANGUAGES CXX
)

# Library
add_library(strata
    src/about.cpp
    src/table.cpp
    src/csv.cpp
    src/csv_reader.cpp
)

target_include_directories(strata
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(strata PUBLIC cxx_std_17)

# Demo application
add_executable(strata_demo
    examples/main.cpp
)

target_link_libraries(strata_demo PRIVATE strata)

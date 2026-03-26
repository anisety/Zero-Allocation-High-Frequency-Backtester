cmake_minimum_required(VERSION 3.16)
project(hft_backtester LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

find_package(pybind11 CONFIG REQUIRED PATHS "$ENV{HOME}/.local/lib/python$(pybind11_VERSION_MAJOR).$(pybind11_VERSION_MINOR)/site-packages/pybind11/share/cmake/pybind11" "$ENV{HOME}/.local/lib/python3.12/site-packages/pybind11/share/cmake/pybind11" "$ENV{HOME}/.local/lib/python3.11/site-packages/pybind11/share/cmake/pybind11" "." )
if (NOT pybind11_FOUND)
    message(STATUS "pybind11 not found through default paths, trying pybind11_DIR from env")
    if(DEFINED ENV{pybind11_DIR})
       set(pybind11_DIR $ENV{pybind11_DIR})
    endif()
    find_package(pybind11 CONFIG REQUIRED)
endif()

add_library(hft_backtester MODULE src/backtester.cpp)
set_target_properties(hft_backtester PROPERTIES PREFIX "" SUFFIX ".so")
target_include_directories(hft_backtester PRIVATE src)
target_link_libraries(hft_backtester PRIVATE pybind11::module)

# For Python import via `python -m pip install -e .`, good when using setup.py with CMake

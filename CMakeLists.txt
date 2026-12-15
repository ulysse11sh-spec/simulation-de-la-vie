cmake_minimum_required(VERSION 3.20)
project(simulation_de_la_vie VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# The codebase uses the SFML 2 API. Fetch a fixed 2.6.2 release instead
# of relying on runner packages that may now provide incompatible SFML 3.
include(FetchContent)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_DOC OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
  SFML
  GIT_REPOSITORY https://github.com/SFML/SFML.git
  GIT_TAG 2.6.2
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(SFML)

add_executable(simulation-de-la-vie src/main.cpp src/simulation.cpp)
target_include_directories(simulation-de-la-vie PRIVATE include)
target_link_libraries(simulation-de-la-vie PRIVATE sfml-graphics sfml-window sfml-system)

if(MSVC)
  target_compile_options(simulation-de-la-vie PRIVATE /W4 /permissive-)
else()
  target_compile_options(simulation-de-la-vie PRIVATE -Wall -Wextra -Wpedantic)
endif()

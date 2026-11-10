cmake_minimum_required(VERSION 3.25)

project(yacppl LANGUAGES CXX)

option(YACPPL_OPT_BUILD_EXAMPLES "Build yacppl examples" ${PROJECT_IS_TOP_LEVEL})
option(YACPPL_OPT_BUILD_TESTS "Build and perform yacppl tests" ${PROJECT_IS_TOP_LEVEL})

add_library(${PROJECT_NAME} INTERFACE)
add_library(${PROJECT_NAME}::${PROJECT_NAME} ALIAS ${PROJECT_NAME})
target_include_directories(${PROJECT_NAME} INTERFACE $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)

# Warning options shared by examples and tests. YACPPL_GNU excludes clang-cl.
set(YACPPL_GNU FALSE)
if(MSVC)
    set(YACPPL_OPTIONS /W4 /WX /permissive- /wd4702) # C4702: unreachable code
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    set(YACPPL_GNU TRUE)
    set(YACPPL_OPTIONS -Wall -Wextra -pedantic-errors -Werror -Wimplicit-fallthrough)
endif()

if(YACPPL_OPT_BUILD_EXAMPLES)
    add_subdirectory(example)
endif()

if(YACPPL_OPT_BUILD_TESTS)
    enable_testing()
    add_subdirectory(test)
endif()

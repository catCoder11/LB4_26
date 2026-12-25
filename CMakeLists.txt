cmake_minimum_required(VERSION 3.21...3.30)
project(LB4_26 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
find_package(Boost QUIET CONFIG)
add_library(hash_map INTERFACE)
if(TARGET Boost::headers)
    target_link_libraries(hash_map INTERFACE Boost::headers)
else()
    # Только заголовки Boost.ContainerHash и его зависимостей.
    foreach(module IN ITEMS config assert mp11 describe container_hash)
        FetchContent_Declare(boost_${module}
            URL https://codeload.github.com/boostorg/${module}/zip/refs/tags/boost-1.86.0
            SOURCE_SUBDIR include)
        FetchContent_MakeAvailable(boost_${module})
        target_include_directories(hash_map SYSTEM INTERFACE
            "${boost_${module}_SOURCE_DIR}/include")
    endforeach()
endif()

# Основная программа
add_executable(main main.cpp)
target_link_libraries(main PRIVATE hash_map)

# GoogleTest — скачивается при конфигурации
FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Тесты
enable_testing()
add_executable(tests tests.cpp)
target_link_libraries(tests PRIVATE GTest::gtest_main hash_map)
include(GoogleTest)
gtest_discover_tests(tests)

# CPack
install(TARGETS main DESTINATION bin)
if(WIN32)
    set(CPACK_GENERATOR "ZIP")
else()
    set(CPACK_GENERATOR "DEB")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Student")
endif()
include(CPack)

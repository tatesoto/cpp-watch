cmake_minimum_required(VERSION 3.14)

project(cpp-watch
  VERSION 0.1.0
  DESCRIPTION "C++17 header-only pretty timer for competitive programming and local debugging"
  HOMEPAGE_URL "https://github.com/tatesoto/cpp-watch"
  LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

add_library(cpp_watch INTERFACE)
add_library(cpp_watch::cpp_watch ALIAS cpp_watch)

target_compile_features(cpp_watch INTERFACE cxx_std_17)
target_include_directories(cpp_watch INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)

option(CPP_WATCH_BUILD_EXAMPLES "Build cpp-watch examples" OFF)
option(CPP_WATCH_BUILD_TESTS "Enable cpp-watch test runner through CTest" OFF)

if(CPP_WATCH_BUILD_EXAMPLES)
  foreach(example basic multi_case modes disable options)
    add_executable(cpp_watch_example_${example} examples/${example}.cpp)
    target_link_libraries(cpp_watch_example_${example} PRIVATE cpp_watch::cpp_watch)
  endforeach()
endif()

if(CPP_WATCH_BUILD_TESTS)
  enable_testing()
  find_program(SH_EXECUTABLE sh REQUIRED)
  add_test(NAME cpp_watch_run_tests
    COMMAND ${SH_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_tests.sh)
endif()

install(TARGETS cpp_watch
  EXPORT cpp-watchTargets
  INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

install(DIRECTORY include/
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

configure_package_config_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/cpp-watchConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/cpp-watchConfig.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/cpp-watch)

write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/cpp-watchConfigVersion.cmake
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMajorVersion)

install(EXPORT cpp-watchTargets
  NAMESPACE cpp_watch::
  FILE cpp-watchTargets.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/cpp-watch)

install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/cpp-watchConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/cpp-watchConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/cpp-watch)

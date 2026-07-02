cmake_minimum_required(VERSION 3.14)
project(bkplift VERSION 1.0.0 LANGUAGES CXX C)

option(BKPLIFT_BUILD_SHARED "Build shared library" OFF)
option(BKPLIFT_BUILD_EXAMPLES "Build example programs" ON)
option(BKPLIFT_BUILD_TESTS "Build unit tests" ON)
option(BKPLIFT_REDUCTION "Enable capacity reduction during lifting" ON)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

set(BKPLIFT_SOURCES src/BKPLift.cpp src/bkplift_c.cpp)
set(BKPLIFT_HEADERS include/BKPLift.h include/BKPLiftSeed.h include/bkplift_c.h)

if(BKPLIFT_BUILD_SHARED)
  add_library(bkplift SHARED ${BKPLIFT_SOURCES})
  target_compile_definitions(bkplift PRIVATE BKPLIFT_EXPORTS)
else()
  add_library(bkplift STATIC ${BKPLIFT_SOURCES})
endif()

target_include_directories(bkplift
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

if(BKPLIFT_REDUCTION)
  target_compile_definitions(bkplift PUBLIC BKPLIFT_ENABLE_REDUCTION)
endif()

target_compile_options(bkplift PRIVATE -Wall -Wextra)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(bkplift PRIVATE -O2)
endif()

find_library(M_LIB m)
if(M_LIB)
  target_link_libraries(bkplift PUBLIC ${M_LIB})
endif()

include(GNUInstallDirs)

install(TARGETS bkplift
  EXPORT bkpliftTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(FILES ${BKPLIFT_HEADERS} DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

install(EXPORT bkpliftTargets
  FILE bkpliftTargets.cmake
  NAMESPACE bkplift::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/bkplift
)

include(CMakePackageConfigHelpers)
configure_package_config_file(
  cmake/bkpliftConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/bkpliftConfig.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/bkplift
)
write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/bkpliftConfigVersion.cmake
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMajorVersion
)
install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/bkpliftConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/bkpliftConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/bkplift
)

if(BKPLIFT_BUILD_EXAMPLES)
  add_subdirectory(examples)
endif()

if(BKPLIFT_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

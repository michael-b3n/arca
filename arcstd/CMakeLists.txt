#
# arcstd is a library per area, each links the ones it builds on: io and setting link core, lua
# links setting, cache and web link lua. core holds util, meta, math, signal, execution and system.
# A library is arcstd_<name>, arca::<name> for projects, and arca::arcstd links all of them.
#
include(arca-dependencies)
include(embedded_scripts)
include(GenerateExportHeader)
# sol2 3.5 is made for Lua 5.1 to 5.4, arca-dependencies takes lua5.4: the unversioned MSYS2
# package already ships 5.5.
find_package(sol2 3.5 REQUIRED)

set(ARCSTD_TARGETS "")
set(ARCSTD_PRIVATE_LIBRARIES "")

#
# Define the library arcstd_<name> of the folders AREAS, linking the arcstd libraries DEPENDS names
# and the PUBLIC_LIBRARIES. It is a DLL with BUILD_SHARED_LIBS, which exports what the macro
# ARCSTD_<NAME>_EXPORT of the generated header arcstd/<name>_export.hpp marks. The detail folder of
# an area holds its private headers, they are not installed. PRIVATE_LIBRARIES are what only the
# sources and the private headers need: a static library passes them on to the link of the users,
# header only ones stay out of the installed package.
#
function(add_arcstd_library name)
  cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "AREAS;DEPENDS;PUBLIC_LIBRARIES;PRIVATE_LIBRARIES")
  set(sources "")
  set(headers "")
  set(private_headers "")
  foreach(area IN LISTS arg_AREAS)
    file(GLOB area_sources CONFIGURE_DEPENDS ${area}/*.cpp ${area}/detail/*.cpp)
    file(GLOB area_headers CONFIGURE_DEPENDS ${area}/*.hpp)
    file(GLOB area_private_headers CONFIGURE_DEPENDS ${area}/detail/*.hpp)
    list(APPEND sources ${area_sources})
    list(APPEND headers ${area_headers})
    list(APPEND private_headers ${area_private_headers})
  endforeach()
  list(TRANSFORM arg_DEPENDS PREPEND arcstd_ OUTPUT_VARIABLE depends)

  set(target arcstd_${name})
  add_library(${target})
  add_library(arca::${name} ALIAS ${target})
  set(export_dir ${CMAKE_CURRENT_BINARY_DIR}/include)
  set(export_header ${export_dir}/arcstd/${name}_export.hpp)
  generate_export_header(${target} BASE_NAME arcstd_${name} EXPORT_FILE_NAME ${export_header})
  # The export header is a file set of its own, a build folder may lie in the sources.
  target_sources(${target}
    PRIVATE ${sources} ${private_headers}
    PUBLIC
      FILE_SET HEADERS BASE_DIRS ${PROJECT_SOURCE_DIR} FILES ${headers}
      FILE_SET export_header TYPE HEADERS BASE_DIRS ${export_dir} FILES ${export_header}
  )
  target_compile_features(${target} PUBLIC cxx_std_26)
  target_compile_definitions(${target}
    PRIVATE ARCSTD_INTERNAL $<$<CONFIG:Debug>:ARCSTD_DEBUG>
    PUBLIC $<$<PLATFORM_ID:Windows>:NOMINMAX>
  )
  # Static, the export macros are empty for the library and for its users.
  if(NOT BUILD_SHARED_LIBS)
    string(TOUPPER ${name} name_upper)
    target_compile_definitions(${target} PUBLIC ARCSTD_${name_upper}_STATIC_DEFINE)
  endif()
  target_link_libraries(${target}
    PUBLIC ${depends} ${arg_PUBLIC_LIBRARIES}
    PRIVATE ${arg_PRIVATE_LIBRARIES}
  )
  # The target all_verify_interface_header_sets compiles each public header on its own: none may
  # include a private one. Hidden by default, a DLL exports what the macros mark on every platform.
  set_target_properties(${target} PROPERTIES
    EXPORT_NAME ${name}
    VERIFY_INTERFACE_HEADER_SETS ON
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
  )

  set(ARCSTD_TARGETS ${ARCSTD_TARGETS} ${target} PARENT_SCOPE)
  set(ARCSTD_PRIVATE_LIBRARIES ${ARCSTD_PRIVATE_LIBRARIES} ${arg_PRIVATE_LIBRARIES} PARENT_SCOPE)
endfunction()

# stdc++exp holds std::stacktrace, which util::exception keeps.
add_arcstd_library(core
  AREAS util meta math signal execution system
  PUBLIC_LIBRARIES Boost::headers magic_enum::magic_enum stdc++exp
  PRIVATE_LIBRARIES
    Boost::filesystem arca_external::spdlog
    $<$<PLATFORM_ID:Windows>:mswsock>
)

add_arcstd_library(io
  AREAS io
  DEPENDS core
  PRIVATE_LIBRARIES arca_external::zip $<BUILD_INTERFACE:rapidcsv::rapidcsv>
)

add_arcstd_library(setting
  AREAS setting
  DEPENDS core
)

add_arcstd_library(lua
  AREAS lua
  DEPENDS setting
  PRIVATE_LIBRARIES arca_external::lua $<BUILD_INTERFACE:sol2::sol2>
)
# The Lua scripts of lua/internal set up the state, a new one needs no other change.
file(GLOB ARCSTD_LUA_INTERNAL CONFIGURE_DEPENDS lua/internal/*.lua)
configure_embedded_scripts(${CMAKE_CURRENT_BINARY_DIR}/lua/internal_scripts.cpp
  HEADER arcstd/lua/detail/internal_scripts.hpp
  NAMESPACE arcstd::lua::internal
  SCRIPTS ${ARCSTD_LUA_INTERNAL}
)
target_sources(arcstd_lua PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/lua/internal_scripts.cpp)

add_arcstd_library(cache
  AREAS cache
  DEPENDS lua
  PRIVATE_LIBRARIES arca_external::sqlite
)

add_arcstd_library(web
  AREAS web
  DEPENDS lua
  PRIVATE_LIBRARIES Boost::url arca_external::curl
)

add_library(arcstd INTERFACE)
add_library(arca::arcstd ALIAS arcstd)
target_link_libraries(arcstd INTERFACE ${ARCSTD_TARGETS})

#
# The package arca: the libraries with their public headers and magic_enum, which they include, and
# the package config, which finds the third party libraries they link.
#
if(ARCA_INSTALL)
  set(ARCA_PACKAGE_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/arca)
  install(TARGETS ${ARCSTD_TARGETS} arcstd magic_enum
    EXPORT arca_targets
    FILE_SET HEADERS
    FILE_SET export_header
  )
  install(EXPORT arca_targets
    NAMESPACE arca::
    FILE arca-targets.cmake
    DESTINATION ${ARCA_PACKAGE_DIR}
  )
  configure_file(${PROJECT_SOURCE_DIR}/tools/cmake/arca-config.cmake.in arca-config.cmake @ONLY)
  install(
    FILES
      ${CMAKE_CURRENT_BINARY_DIR}/arca-config.cmake
      ${PROJECT_SOURCE_DIR}/tools/cmake/arca-dependencies.cmake
    DESTINATION ${ARCA_PACKAGE_DIR}
  )
endif()

# arcstd for the tests of its internals, with the private headers and what they need. Static only:
# a DLL exports the interface, not the internals.
if(ARCA_BUILD_TESTS AND NOT BUILD_SHARED_LIBS)
  add_library(arcstd_internals INTERFACE)
  target_compile_definitions(arcstd_internals INTERFACE ARCSTD_INTERNAL)
  target_link_libraries(arcstd_internals INTERFACE ${ARCSTD_TARGETS} ${ARCSTD_PRIVATE_LIBRARIES})
endif()

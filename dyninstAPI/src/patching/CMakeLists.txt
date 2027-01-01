include_guard(GLOBAL)

set(
  _headers
  function.h
  instMapping.h
  instPoint.h
  patch_block.h
  patch_edge.h
  patch.h
  Patching.h
)

set(
  _sources
  function.C
  instPoint.C
  Patching.C
  patch_block.C
  patch_edge.C
)

dyninst_library(
  dyninstAPI_patching
  INTERNAL_LIBRARY
  SOURCE_FILES ${_sources}
  PRIVATE_HEADER_FILES ${_headers}
  DYNINST_DEPS common parseAPI patchAPI pcontrol
)

set(
  _inc_dirs
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/..
  ${CMAKE_CURRENT_SOURCE_DIR}/../../h
)

target_include_directories(dyninstAPI_patching PRIVATE $<BUILD_INTERFACE:${_inc_dirs}>)

unset(_headers)
unset(_sources)

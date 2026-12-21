set(SRC_DIR ${CMAKE_CURRENT_LIST_DIR})

# =============================================================================
# GameMaker iOS integration (optional)
# =============================================================================
set(EXT_GM_XCODEPROJ_OVERRIDE "/ABS/PATH/TO/GAME.xcodeproj" CACHE STRING "" FORCE)
set(EXT_GM_APP_TARGET_OVERRIDE "" CACHE STRING "" FORCE)

set(EXT_PUBLIC_HEADERS_IOS
    "${CMAKE_SOURCE_DIR}/src/ios/${PROJECT_NAME}_ios.h;${CMAKE_SOURCE_DIR}/code_gen/ios/${PROJECT_NAME}Internal_ios.h"
    CACHE STRING "Semicolon-separated list of public headers to embed in the iOS xcframework")
set(EXT_PUBLIC_HEADERS_TVOS "" CACHE STRING "not built")

# =============================================================================
# Sources
#  - src/core: everything that translates, without platform code
#  - src/native: the GML functions, the thread, files
#  - src/web: only for tools/web/build_wasm.sh
# =============================================================================
file(GLOB TARGET_SRCS CONFIGURE_DEPENDS "${SRC_DIR}/native/*.cpp" "${SRC_DIR}/core/*.cpp")

if(ANDROID)
  # Devices with 16 KB memory pages (required by Google Play): NDK r28 aligns by default, r27 needs this
  target_link_options(${PROJECT_NAME} PRIVATE "-Wl,-z,max-page-size=16384")
  target_link_libraries(${PROJECT_NAME} PRIVATE android)
elseif(APPLE AND CMAKE_OSX_SYSROOT MATCHES "iphone")
  file(GLOB _IOS_SRCS CONFIGURE_DEPENDS "${SRC_DIR}/ios/*.mm")
  list(APPEND TARGET_SRCS ${_IOS_SRCS})
endif()

if(MSVC)
  file(TO_NATIVE_PATH "${CMAKE_SOURCE_DIR}" _native_dir)
  target_compile_options(${PROJECT_NAME} PRIVATE /utf-8 /bigobj "/d1trimfile:${_native_dir}")
  target_link_options(${PROJECT_NAME} PRIVATE "/PDBALTPATH:%_PDB%")
else()
  target_compile_options(${PROJECT_NAME} PRIVATE "-ffile-prefix-map=${CMAKE_SOURCE_DIR}=GMTranslate")
endif()

target_sources(${PROJECT_NAME} PRIVATE ${TARGET_SRCS})
target_include_directories(${PROJECT_NAME} PRIVATE "${SRC_DIR}" "${SRC_DIR}/native")

# The arithmetic must be optimised, also in builds for size
if(NOT MSVC)
  set_source_files_properties("${SRC_DIR}/core/tl_kernels.cpp" "${SRC_DIR}/core/tl_model.cpp" PROPERTIES COMPILE_OPTIONS "-O3")
endif()

# The working side without GameMaker, for measurements on the command line: -DGMT_BENCH=ON, see tools/bench/bench.cpp
if(GMT_BENCH)
  file(GLOB _bench CONFIGURE_DEPENDS "${SRC_DIR}/core/*.cpp")
  list(FILTER _bench EXCLUDE REGEX "tl_front")
  add_executable(gmt_bench "${CMAKE_SOURCE_DIR}/../../../../../tools/bench/bench.cpp" ${_bench})
  target_include_directories(gmt_bench PRIVATE "${SRC_DIR}/core")
  target_compile_features(gmt_bench PRIVATE cxx_std_17)
endif()

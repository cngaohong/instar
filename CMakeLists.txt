cmake_minimum_required(VERSION 3.20)
project(JyotishStudio VERSION 0.1.0 LANGUAGES C CXX)

# Windows 可执行文件图标（.rc）需要 RC 语言；其它平台不需要。
if(WIN32)
    enable_language(RC)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(JYOTISH_BUILD_GUI "Build Qt 6 GUI" OFF)

set(SWISSEPH_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/pyswisseph-2.10.3.2/libswe")
set(SWISSEPH_SOURCES
    "${SWISSEPH_DIR}/swecl.c"
    "${SWISSEPH_DIR}/swedate.c"
    "${SWISSEPH_DIR}/swehel.c"
    "${SWISSEPH_DIR}/swehouse.c"
    "${SWISSEPH_DIR}/swejpl.c"
    "${SWISSEPH_DIR}/swemmoon.c"
    "${SWISSEPH_DIR}/swemplan.c"
    "${SWISSEPH_DIR}/sweph.c"
    "${SWISSEPH_DIR}/swephlib.c")

add_library(swisseph STATIC ${SWISSEPH_SOURCES})
target_include_directories(swisseph PUBLIC "${SWISSEPH_DIR}")
target_compile_definitions(swisseph PUBLIC _CRT_SECURE_NO_WARNINGS)
if(NOT MSVC)
    target_link_libraries(swisseph PUBLIC m)
endif()

add_library(jyotish_core
    src/core/AstroTypes.cpp
    src/core/Ayanamsa.cpp
    src/core/ChartFile.cpp
    src/core/Coordinate.cpp
    src/core/DataPath.cpp
    src/core/DateTimeUtils.cpp
    src/core/EphemerisPath.cpp
    src/core/PlatformPath.cpp
    src/core/Nakshatra.cpp
    src/core/Panchanga.cpp
    src/core/Pinyin.cpp
    src/core/PinyinTable.cpp
    src/core/PlaceDatabase.cpp
    src/core/ZoneOffsets.cpp
    src/core/SwissEphemerisAdapter.cpp
    src/core/VedicCalculator.cpp
    src/core/VargaCalculator.cpp
    src/core/ShadbalaCalculator.cpp
    src/core/AshtakavargaCalculator.cpp
    src/core/DashaTransitAnalysis.cpp
    src/core/DashaTimeline.cpp
    src/core/VimshottariDasha.cpp
    src/core/YogaCalculator.cpp
    src/core/JaiminiCalculator.cpp)
target_include_directories(jyotish_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(jyotish_core PUBLIC swisseph)

add_executable(jyotish-cli src/console/main.cpp)
target_link_libraries(jyotish-cli PRIVATE jyotish_core)

# 把 GCC 运行时静态链进来：否则 libstdc++-6.dll / libgcc_s_seh-1.dll 必须能在 PATH 上，
# 用户从资源管理器双击时会因找不到 DLL 而静默失败。
function(jyotish_use_static_runtime target)
    if(MINGW)
        target_link_options(${target} PRIVATE -static-libgcc -static-libstdc++ -static)
    endif()
endfunction()

# 将 Swiss Ephemeris 高精度数据复制到可执行程序旁边的 ephe 目录。
file(GLOB JYOTISH_EPHE_FILES "${CMAKE_CURRENT_SOURCE_DIR}/ephe/*.se1")
function(jyotish_copy_ephemeris target)
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${target}>/ephe")
    foreach(ephe_file IN LISTS JYOTISH_EPHE_FILES)
        get_filename_component(ephe_name "${ephe_file}" NAME)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${ephe_file}" "$<TARGET_FILE_DIR:${target}>/ephe/${ephe_name}")
    endforeach()
endfunction()

# 地名库（data/cities.csv）与时区偏移表随可执行文件分发。
# 用独立目标而不是 POST_BUILD：数据文件更新时目标不会重新链接，
# POST_BUILD 就不会跑，程序中会读到旧地名库。
function(jyotish_copy_data target)
    add_custom_target(${target}_copy_data ALL
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${target}>/data"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_SOURCE_DIR}/data/cities.csv"
                "$<TARGET_FILE_DIR:${target}>/data/cities.csv"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_SOURCE_DIR}/data/zone_offsets.csv"
                "$<TARGET_FILE_DIR:${target}>/data/zone_offsets.csv"
        COMMENT "Copying place database for ${target}")
    add_dependencies(${target} ${target}_copy_data)
endfunction()

jyotish_use_static_runtime(jyotish-cli)
jyotish_copy_ephemeris(jyotish-cli)
jyotish_copy_data(jyotish-cli)

enable_testing()
add_executable(core_smoke tests/core_smoke.cpp)
target_link_libraries(core_smoke PRIVATE jyotish_core)
jyotish_use_static_runtime(core_smoke)
add_test(NAME core_smoke COMMAND core_smoke)

add_executable(varga_smoke tests/varga_smoke.cpp)
target_link_libraries(varga_smoke PRIVATE jyotish_core)
jyotish_use_static_runtime(varga_smoke)
add_test(NAME varga_smoke COMMAND varga_smoke)

add_executable(shadbala_smoke tests/shadbala_smoke.cpp)
target_link_libraries(shadbala_smoke PRIVATE jyotish_core)
jyotish_use_static_runtime(shadbala_smoke)
add_test(NAME shadbala_smoke COMMAND shadbala_smoke)

add_executable(ashtakavarga_smoke tests/ashtakavarga_smoke.cpp)
target_link_libraries(ashtakavarga_smoke PRIVATE jyotish_core)
jyotish_use_static_runtime(ashtakavarga_smoke)
add_test(NAME ashtakavarga_smoke COMMAND ashtakavarga_smoke)

add_executable(dasha_transit_smoke tests/dasha_transit_smoke.cpp)
target_link_libraries(dasha_transit_smoke PRIVATE jyotish_core)
jyotish_use_static_runtime(dasha_transit_smoke)
add_test(NAME dasha_transit_smoke COMMAND dasha_transit_smoke)

add_executable(dasha_timeline_smoke tests/dasha_timeline_smoke.cpp)
target_link_libraries(dasha_timeline_smoke PRIVATE jyotish_core)
jyotish_use_static_runtime(dasha_timeline_smoke)
add_test(NAME dasha_timeline_smoke COMMAND dasha_timeline_smoke)

add_executable(coordinate_smoke tests/coordinate_smoke.cpp)
target_link_libraries(coordinate_smoke PRIVATE jyotish_core)
jyotish_use_static_runtime(coordinate_smoke)
add_test(NAME coordinate_smoke COMMAND coordinate_smoke)

add_executable(ayanamsa_smoke tests/ayanamsa_smoke.cpp)
target_link_libraries(ayanamsa_smoke PRIVATE jyotish_core)
jyotish_use_static_runtime(ayanamsa_smoke)
add_test(NAME ayanamsa_smoke COMMAND ayanamsa_smoke)

add_executable(place_smoke tests/place_smoke.cpp)
target_link_libraries(place_smoke PRIVATE jyotish_core)
jyotish_use_static_runtime(place_smoke)
jyotish_copy_data(place_smoke)
add_test(NAME place_smoke COMMAND place_smoke)

if(JYOTISH_BUILD_GUI)
    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTORCC ON)
    set(CMAKE_AUTOUIC ON)
    find_package(Qt6 REQUIRED COMPONENTS Widgets PrintSupport)
    add_subdirectory(src/gui)
endif()

add_executable(chartfile_smoke tests/chartfile_smoke.cpp)
target_link_libraries(chartfile_smoke PRIVATE jyotish_core)
jyotish_use_static_runtime(chartfile_smoke)
jyotish_copy_data(chartfile_smoke)
add_test(NAME chartfile_smoke COMMAND chartfile_smoke)

# 分发路径：拷到含中文/空格的目录后仍能定位 ephe 与 data。
add_executable(path_smoke tests/path_smoke.cpp)
target_link_libraries(path_smoke PRIVATE jyotish_core)
jyotish_use_static_runtime(path_smoke)
add_test(NAME path_smoke COMMAND path_smoke)

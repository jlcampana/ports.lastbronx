cmake_minimum_required(VERSION 3.20)
project(lastbronx CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

# El sustituto del framework de MAME (src/core) y el decodificador/analizador del i960 (src/rec)
add_library(i960core STATIC
	src/core/mame_shim.cpp
	third_party/mame/i960/i960dis.cpp
	src/rec/i960_analyse.cpp
)
target_include_directories(i960core PUBLIC src/core/shim_include)
# El juego hace su aritmética float con un redondeo por operación (como vf2-recomp)
target_compile_options(i960core PRIVATE -ffp-contract=off)

add_executable(lbdis tools/lbdis.cpp)
target_link_libraries(lbdis PRIVATE i960core)

add_executable(lbcov tools/lbcov.cpp)

add_executable(sharcdis tools/sharcdis.cpp third_party/mame/sharc/sharc_dasm.cpp)
target_link_libraries(sharcdis PRIVATE i960core)

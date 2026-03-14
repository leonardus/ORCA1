cmake_minimum_required(VERSION 3.21)
project(ORCA LANGUAGES C CXX)
set(CMAKE_VERBOSE_MAKEFILE ON)
#set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
#set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
#set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
include_directories("${PROJECT_SOURCE_DIR}")

# Nintendo GameCube platform configuration
add_compile_options("SHELL:-proc gekko -fp hardware -align powerpc")
add_compile_definitions("EPPC" "HW2" "MARLIN=DI" "__HWSIM=0" "ORCA" "GEKKO" "GX_REV=2" "BUG_CLR_LOAD_DLY" "BUG_XF_STALL")

add_compile_options("SHELL:-i-")
add_compile_options("SHELL:-I$ENV{DOLPHIN_ROOT}/include")
add_compile_options("SHELL:-ir \"$ENV{CWFOLDER}/PowerPC_EABI_Support/Msl/Msl_c\"")
add_compile_options("SHELL:-ir \"$ENV{CWFOLDER}/PowerPC_EABI_Support/Msl/Msl_c++\"")
add_compile_options("SHELL:-I\"$ENV{CWFOLDER}/PowerPC_EABI_Support/Runtime/Inc\"")
add_compile_options("SHELL:-I\"$ENV{CWFOLDER}/PowerPC_EABI_Support/MetroTRK\"")
add_compile_options("SHELL:-I\"${CMAKE_SOURCE_DIR}/src\"")

add_link_options("SHELL:-unused -nodefaults -fp hardware -g")
add_link_options("SHELL:-lcf $ENV{DOLPHIN_ROOT}/include/dolphin/eppc.HW2.lcf")
link_directories(
	"$ENV{CWFOLDER}/PowerPC_EABI_Support/MSL/MSL_C/PPC_EABI/Lib"
	"$ENV{CWFOLDER}/PowerPC_EABI_Support/MSL/MSL_C++/PPC_EABI/Lib"
	"$ENV{CWFOLDER}/PowerPC_EABI_Support/Runtime/Lib"
	"$ENV{CWFOLDER}/PowerPC_EABI_Support/MetroTRK"
	"$ENV{DOLPHIN_ROOT}/HW2/lib"
)
set(CMAKE_LINK_LIBRARY_SUFFIX ".a")
set(DEBUG_CHANNEL_LIBS amcstubs.a odemustubs.a)
set(METROWERKS_LIBS TRK_MINNOW_DOLPHIN.a Runtime.PPCEABI.H.a MSL_C.PPCEABI.bare.H.a MSL_C++.PPCEABI.bare.H.a)
set(DOLPHIN_SDK_LIBS base.a os.a db.a mtx.a dvd.a vi.a demo.a pad.a ai.a ar.a ax.a dsp.a card.a hio.a perf.a gx.a G2D.a texPalette.a fileCache.a support.a si.a exi.a)
# End Nintendo GameCube platform configuration

add_compile_options("SHELL:-cwd include -enum int -W off -once -O4,p -inline auto -pragma \"warn_notinlined off\"")

add_library(lua OBJECT)
target_compile_options(lua PRIVATE "SHELL:-dialect c++ -DLUA_USE_LONGJMP -DLUA_NOBUILTIN")
target_sources(lua
	PRIVATE lua/lapi.c lua/lauxlib.c lua/lbaselib.c lua/lcode.c lua/lcorolib.c lua/lctype.c lua/ldblib.c lua/ldebug.c lua/ldo.c lua/ldump.c lua/lfunc.c lua/lgc.c lua/linit.c lua/liolib.c lua/llex.c lua/lmathlib.c lua/lmem.c lua/loadlib.c lua/lobject.c lua/lopcodes.c lua/loslib.c lua/lparser.c lua/lstate.c lua/lstring.c lua/lstrlib.c lua/ltable.c lua/ltablib.c lua/ltm.c lua/lundump.c lua/lutf8lib.c lua/lvm.c lua/lzio.c
)

add_executable(ORCA)
set_target_properties(ORCA PROPERTIES OUTPUT_NAME ORCA.ELF)
target_sources(ORCA
	PRIVATE src/anim.cpp src/audio.cpp src/filesystem.cpp src/geometry.cpp src/input.cpp src/main.cpp src/mem.cpp src/model.cpp src/render.cpp src/render2d.cpp src/render3d.cpp src/scripting.cpp src/bindings.cpp src/texture.cpp src/uielem.cpp src/usb.cpp src/bindings/b_anim.cpp src/bindings/b_audio.cpp src/bindings/b_camera.cpp src/bindings/b_color.cpp src/bindings/b_graphics.cpp src/bindings/b_input.cpp src/bindings/b_lighting.cpp src/bindings/b_mesh.cpp src/bindings/b_model.cpp src/bindings/b_module.cpp src/bindings/b_rawbuf.cpp src/bindings/b_texture.cpp src/bindings/b_ui.cpp src/bindings/b_vec2.cpp src/bindings/b_vec3.cpp
)
target_link_libraries(ORCA
	PRIVATE lua ${DOLPHIN_SDK_LIBS} ${METROWERKS_LIBS} ${DEBUG_CHANNEL_LIBS}
)

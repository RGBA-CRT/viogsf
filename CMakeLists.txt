cmake_minimum_required(VERSION 3.5...3.31)

set(TARGET_NAME viogsf)
project(${TARGET_NAME} LANGUAGES C CXX)

set(BASE_DIR ${CMAKE_CURRENT_SOURCE_DIR})

option(BUILD_VIOGSF_BIN "build core library viogsf.bin" ON)
option(BUILD_PLUGIN_KB_STANDALONE "build kbviogsf.kpi" OFF)

set(COMPILE_OPTIONS)
set(LINK_OPTIONS)
set(LIBS)

set(SOURCES

    ${BASE_DIR}/vbam/apu/Blip_Buffer.cpp
    ${BASE_DIR}/vbam/apu/Effects_Buffer.cpp
    ${BASE_DIR}/vbam/apu/Gb_Apu.cpp
    ${BASE_DIR}/vbam/apu/Gb_Oscs.cpp
    ${BASE_DIR}/vbam/apu/Multi_Buffer.cpp
    ${BASE_DIR}/vbam/gba/bios.cpp
    ${BASE_DIR}/vbam/gba/GBA-arm.cpp
    ${BASE_DIR}/vbam/gba/GBA-thumb.cpp
    ${BASE_DIR}/vbam/gba/GBA.cpp
    ${BASE_DIR}/vbam/gba/Sound.cpp

	${BASE_DIR}/viogsf/drvimpl.cpp
	${BASE_DIR}/xsfc/xsfdrv.c
	${BASE_DIR}/viogsf/mp2k.cpp
)

set(NOSTDLIBC++_ENABLED ON)
if(NOSTDLIBC++_ENABLED)
	set(SOURCES ${SOURCES} ${BASE_DIR}/viogsf/nostdc++.cpp)
	list(APPEND LINK_OPTIONS -nostdlib++)
	# target_compile_options(${TARGET_NAME} PUBLIC  $<$<COMPILE_LANGUAGE:CXX>:-nostdlib++>)
endif()


if(WIN32)
	set(DEF_FILE ${BASE_DIR}/viogsf/viogsf_core.def)
	list(APPEND EXTRA_SOURCES
		# ${BASE_DIR}/src/plugins/xsfc/xsfui.rc
	)
else()
	message(FATAL_ERROR "This project currently supports Windows targets only.")
endif()

list(APPEND COMPILE_OPTIONS -DVIOGSF_MOD)
if(NOT MSVC)
	list(APPEND COMPILE_OPTIONS -fomit-frame-pointer)
	list(APPEND COMPILE_OPTIONS -fno-exceptions)
	list(APPEND COMPILE_OPTIONS -fno-asynchronous-unwind-tables -fno-unwind-tables)
	list(APPEND COMPILE_OPTIONS -ffunction-sections -fdata-sections)

	list(APPEND LINK_OPTIONS -Wl,-Map=${TARGET_NAME}.map)
	list(APPEND LINK_OPTIONS -static-libgcc)
	# list(APPEND LINK_OPTIONS -static-libstdc++)
	list(APPEND LINK_OPTIONS -Wl,-cref)
	list(APPEND LINK_OPTIONS -Wl,--enable-stdcall-fixup)
	list(APPEND LINK_OPTIONS -Wl,--gc-sections)
	
	if(CMAKE_BUILD_TYPE STREQUAL "Debug")
		list(APPEND LINK_OPTIONS -fstack-protector)
		list(APPEND LIBS PRIVATE ssp)
	else()
		# list(APPEND COMPILE_OPTIONS -flto)
		list(APPEND COMPILE_OPTIONS -Os)
	endif()
else()
	list(APPEND LINK_OPTIONS "/MAP:${TARGET_NAME}.map")
endif()

find_package(ZLIB REQUIRED)
list(APPEND LIBS PRIVATE ZLIB::ZLIB)

if(BUILD_VIOGSF_BIN)
	add_library(${TARGET_NAME} SHARED ${SOURCES} ${EXTRA_SOURCES} ${DEF_FILE})

	target_compile_options(${TARGET_NAME} PUBLIC  $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>)
	target_include_directories(${TARGET_NAME} PRIVATE
		${BASE_DIR}/
	)
	
	set_target_properties(${TARGET_NAME} PROPERTIES PREFIX "")
	set_target_properties(${TARGET_NAME} PROPERTIES SUFFIX ".bin")

	target_compile_options(${TARGET_NAME} PUBLIC ${COMPILE_OPTIONS})
	target_link_options(${TARGET_NAME} PUBLIC ${LINK_OPTIONS})
	target_link_libraries(${TARGET_NAME} PRIVATE ${LIBS})
	set_property(TARGET ${TARGET_NAME} PROPERTY CXX_STANDARD 11)

	install(TARGETS ${TARGET_NAME}
		RUNTIME DESTINATION bin
		LIBRARY DESTINATION lib
		ARCHIVE DESTINATION lib
	)
endif()

if(BUILD_PLUGIN_KB_STANDALONE)
	add_subdirectory(cmake/kb/standalone)
endif()

cmake_minimum_required(VERSION 3.5...3.31)

set(TARGET_NAME kbviogsf)
project(${TARGET_NAME} LANGUAGES C CXX)

# splayer改造: viogsf.binとkbviogsf.kpiを分離しない
set(PLUGIN_COMPILE_OPTIONS ${COMPILE_OPTIONS} -DKPI_STANDALONE)

set(PLUGIN_LINK_OPTIONS ${LINK_OPTIONS})
set(PLUGIN_LIBS ${LIBS} shlwapi)
set(PLUGIN_SRC
	${SOURCES}
    ${BASE_DIR}/xsfc/kpixsf.c
)

if(WIN32)
	set(PLUGIN_DEF_FILE ${BASE_DIR}/cmake/kb/standalone/kbviogsf.def)
endif()

add_library(${TARGET_NAME} SHARED ${PLUGIN_SRC} ${PLUGIN_DEF_FILE})

target_compile_options(${TARGET_NAME} PUBLIC  $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>)

target_include_directories(${TARGET_NAME} PRIVATE
	${BASE_DIR}/
)

set_target_properties(${TARGET_NAME} PROPERTIES PREFIX "")
set_target_properties(${TARGET_NAME} PROPERTIES SUFFIX ".kpi")

target_compile_options(${TARGET_NAME} PUBLIC ${PLUGIN_COMPILE_OPTIONS})
target_link_options(${TARGET_NAME} PUBLIC ${PLUGIN_LINK_OPTIONS})
target_link_libraries(${TARGET_NAME} PRIVATE ${PLUGIN_LIBS})
set_property(TARGET ${TARGET_NAME} PROPERTY CXX_STANDARD 11)

install(TARGETS ${TARGET_NAME}
	RUNTIME DESTINATION bin
	LIBRARY DESTINATION lib
	ARCHIVE DESTINATION lib
)

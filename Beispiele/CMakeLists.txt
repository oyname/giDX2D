# Jedes Spiel bekommt einen eigenen Ordner mit der EXE und seinen Daten.
function(beispiel name)
	file(GLOB quellen CONFIGURE_DEPENDS ${name}/*.cpp ${name}/*.h)
	add_executable(${name} WIN32 ${quellen})
	target_link_libraries(${name} PRIVATE gidx2d)
	target_compile_definitions(${name} PRIVATE NOMINMAX)
	target_compile_options(${name} PRIVATE /W4)
	set_target_properties(${name} PROPERTIES
		RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIG>/${name}"
		VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:${name}>")
	foreach(daten ${ARGN})
		if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/${name}/${daten}")
			set(befehl copy_directory)
		else()
			set(befehl copy_if_different)
		endif()
		add_custom_command(TARGET ${name} POST_BUILD COMMAND ${CMAKE_COMMAND} -E ${befehl}
			"${CMAKE_CURRENT_SOURCE_DIR}/${name}/${daten}" "$<TARGET_FILE_DIR:${name}>/${daten}")
	endforeach()
endfunction()

beispiel(Snake media)
beispiel(DetriZ media)
beispiel(THB GFX_DATA SND_DATA LVL_DATA OBJ_DATA INIT.txt LOADER.txt)

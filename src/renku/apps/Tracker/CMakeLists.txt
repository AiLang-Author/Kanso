# Tracker application. The archive must not define main: the link probe
# whole-archives every .a. RENKU_STATIC_ARCHIVE empties main() in this TU.
add_library(renku_Tracker STATIC main.cpp)
target_include_directories(renku_Tracker PRIVATE
	${RENKU_SOURCE_DIR}/libs/include/flat
	${RENKU_SOURCE_DIR}/kits/tracker
)
target_compile_definitions(renku_Tracker PRIVATE RENKU_STATIC_ARCHIVE)
renku_configure_kit(renku_Tracker)
target_link_libraries(renku_Tracker PUBLIC renku_tracker)

if(RENKU_LINK_PROGRAMS)
	add_executable(Tracker main.cpp)
	target_include_directories(Tracker PRIVATE
		${RENKU_SOURCE_DIR}/libs/include/flat
		${RENKU_SOURCE_DIR}/kits/tracker
	)
	renku_configure_kit(Tracker)
	target_link_libraries(Tracker PRIVATE renku_tracker)
endif()

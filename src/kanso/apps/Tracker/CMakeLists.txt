# Tracker application. The archive must not define main: the link probe
# whole-archives every .a. KANSO_STATIC_ARCHIVE empties main() in this TU.
add_library(kanso_Tracker STATIC main.cpp)
target_include_directories(kanso_Tracker PRIVATE
	${KANSO_SOURCE_DIR}/libs/include/flat
	${KANSO_SOURCE_DIR}/kits/tracker
)
target_compile_definitions(kanso_Tracker PRIVATE KANSO_STATIC_ARCHIVE)
kanso_configure_kit(kanso_Tracker)
target_link_libraries(kanso_Tracker PUBLIC kanso_tracker)

if(KANSO_LINK_PROGRAMS)
	add_executable(Tracker main.cpp)
	target_include_directories(Tracker PRIVATE
		${KANSO_SOURCE_DIR}/libs/include/flat
		${KANSO_SOURCE_DIR}/kits/tracker
	)
	kanso_configure_kit(Tracker)
	kanso_add_resources(Tracker Tracker.rdef)
endif()

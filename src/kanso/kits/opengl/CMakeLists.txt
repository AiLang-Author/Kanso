find_package(PkgConfig REQUIRED)

add_library(kanso_opengl STATIC GLView.cpp)
target_include_directories(kanso_opengl PUBLIC
	${KANSO_SOURCE_DIR}/libs/include/flat)
kanso_configure_kit(kanso_opengl)

add_library(kanso_glu STATIC GLU.cpp)
target_include_directories(kanso_glu PUBLIC
	${KANSO_SOURCE_DIR}/libs/include/flat)
kanso_configure_kit(kanso_glu)

# Host links the installed Mesa. The guest image has libglapi and libEGL
# (GLX is off, so there is no libGL.so from Mesa).
if(CMAKE_CROSSCOMPILING)
	set(KANSO_GL_DRIVER_LIBS glapi EGL CACHE INTERNAL
		"Mesa libraries a GL app links besides libGL.so")
else()
	find_library(KANSO_MESA_GL GL REQUIRED)
	find_library(KANSO_MESA_EGL EGL REQUIRED)
	set(KANSO_GL_DRIVER_LIBS ${KANSO_MESA_GL} ${KANSO_MESA_EGL} CACHE INTERNAL
		"Mesa libraries a GL app links besides libGL.so")
endif()

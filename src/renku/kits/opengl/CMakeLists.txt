find_package(PkgConfig REQUIRED)

add_library(renku_opengl STATIC GLView.cpp)
target_include_directories(renku_opengl PUBLIC
	${RENKU_SOURCE_DIR}/libs/include/flat)
renku_configure_kit(renku_opengl)

add_library(renku_glu STATIC GLU.cpp)
target_include_directories(renku_glu PUBLIC
	${RENKU_SOURCE_DIR}/libs/include/flat)
renku_configure_kit(renku_glu)

# Host links the installed Mesa. The guest image has libglapi and libEGL
# (GLX is off, so there is no libGL.so from Mesa).
if(CMAKE_CROSSCOMPILING)
	set(RENKU_GL_DRIVER_LIBS glapi EGL CACHE INTERNAL
		"Mesa libraries a GL app links besides libGL.so")
else()
	find_library(RENKU_MESA_GL GL REQUIRED)
	find_library(RENKU_MESA_EGL EGL REQUIRED)
	set(RENKU_GL_DRIVER_LIBS ${RENKU_MESA_GL} ${RENKU_MESA_EGL} CACHE INTERNAL
		"Mesa libraries a GL app links besides libGL.so")
endif()

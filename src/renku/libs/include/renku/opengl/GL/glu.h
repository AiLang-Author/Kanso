/* Renku GLU. The two calls GLTeapot and Haiku3D make.
 * Stock libGLU needs libGL from GLX, which this image does not have.
 */
#ifndef __glu_h__
#define __glu_h__

#include <GL/gl.h>

#ifdef __cplusplus
extern "C" {
#endif

void gluPerspective(GLdouble fovy, GLdouble aspect, GLdouble zNear,
	GLdouble zFar);
const GLubyte* gluErrorString(GLenum error);

#ifdef __cplusplus
}
#endif

#endif

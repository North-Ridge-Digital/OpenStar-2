/*! @file
    @brief this file is part of the viz pluginlib.
 */

/* ============================================================================= *
 *                                                                               *
 *  Copyright 2006 PEAK software technologies GmbH                               *
 *  All Rights Reserved.                                                         *
 *                                                                               *
 *  This is PROPRIETARY SOURCE CODE of PEAK software technologies GmbH;          *
 *  the contents of this file may not be disclosed to third parties, copied or   *
 *  duplicated in any form, in whole or in part, without the prior written       *
 *  permission of PEAK software technologies GmbH                                *
 *                                                                               *
 * ============================================================================= */

/*  CAUTION: 
 *  --------
 *  This file contains no user-modifiable data
 *  Under no circumstances change anything in this file without an
 *  explicit order from an employee of PEAK software technologies GmbH
 *
 */

#ifndef __vizOGLAccess_h__
#define __vizOGLAccess_h__


#ifdef _WINNT
#include <windows.h>
#endif


#include <GL/gl.h>
#include <GL/glu.h>

#ifdef __cplusplus
    #define EXTERN_C    extern "C"
#else
    #define EXTERN_C
#endif

#undef PLUGINFUNC
#undef PLUGIN_EXTERN

#ifdef _WINNT
    #if defined(_WINDLL) || defined(_USRDLL)
        #define PLUGINFUNC      EXTERN_C __declspec(dllexport)
        #define PLUGIN_EXTERN   EXTERN_C __declspec(dllimport)
    #else
        #define PLUGINFUNC      EXTERN_C __declspec(dllexport)
        #define PLUGIN_EXTERN   EXTERN_C __declspec(dllexport)
    #endif
#else
    #define PLUGINFUNC
    #define PLUGIN_EXTERN   extern
#endif


#ifdef __cplusplus
extern "C" {
#endif
    #define VIZGLFUNC(v)    vizGL_##v
    #define VIZ_OPENGL_API  PLUGIN_EXTERN

    VIZ_OPENGL_API void VIZGLFUNC(glAccum) (GLenum, GLfloat);
    VIZ_OPENGL_API void VIZGLFUNC(glAlphaFunc) (GLenum, GLclampf);
    VIZ_OPENGL_API void VIZGLFUNC(glBegin) (GLenum);
    VIZ_OPENGL_API void VIZGLFUNC(glBindTexture) (GLenum, GLuint);
    VIZ_OPENGL_API void VIZGLFUNC(glBitmap) (GLsizei, GLsizei, GLfloat, GLfloat, GLfloat, GLfloat, const GLubyte*);
    VIZ_OPENGL_API void VIZGLFUNC(glBlendFunc) (GLenum, GLenum);
    VIZ_OPENGL_API void VIZGLFUNC(glBlendFuncSeparateEXT) (GLenum, GLenum, GLenum, GLenum);
    VIZ_OPENGL_API void VIZGLFUNC(glBlendEquationEXT) (int);
    VIZ_OPENGL_API void VIZGLFUNC(glCallList) (GLuint);
    VIZ_OPENGL_API void VIZGLFUNC(glCallLists) (GLsizei, GLenum, const GLvoid*);
    VIZ_OPENGL_API void VIZGLFUNC(glClear) (GLbitfield);
    VIZ_OPENGL_API void VIZGLFUNC(glClearAccum) (GLfloat, GLfloat, GLfloat, GLfloat);
    VIZ_OPENGL_API void VIZGLFUNC(glClearColor) (GLclampf, GLclampf, GLclampf, GLclampf);
    VIZ_OPENGL_API void VIZGLFUNC(glClearDepth) (GLclampd);
    VIZ_OPENGL_API void VIZGLFUNC(glClearStencil) (GLint);
    VIZ_OPENGL_API void VIZGLFUNC(glColor3ub) (GLubyte, GLubyte, GLubyte);
    VIZ_OPENGL_API void VIZGLFUNC(glColor4ub) (GLubyte, GLubyte, GLubyte, GLubyte);
    VIZ_OPENGL_API void VIZGLFUNC(glColor3f) (GLfloat, GLfloat, GLfloat);
    VIZ_OPENGL_API void VIZGLFUNC(glColor4f) (GLfloat, GLfloat, GLfloat, GLfloat);
    VIZ_OPENGL_API void VIZGLFUNC(glColor3fv) (const GLfloat*);
    VIZ_OPENGL_API void VIZGLFUNC(glColor4fv) (const GLfloat*);
    VIZ_OPENGL_API void VIZGLFUNC(glColor4ubv) (const GLubyte*);
    VIZ_OPENGL_API void VIZGLFUNC(glColorMask) (GLboolean, GLboolean, GLboolean, GLboolean);
    VIZ_OPENGL_API void VIZGLFUNC(glColorMaterial) (GLenum, GLenum);
    VIZ_OPENGL_API void VIZGLFUNC(glColorPointer) (GLint, GLenum, GLsizei, const GLvoid*);
    VIZ_OPENGL_API void VIZGLFUNC(glCopyTexSubImage2D) (GLenum, GLint, GLint, GLint, GLint, GLint, GLsizei, GLsizei);
    VIZ_OPENGL_API void VIZGLFUNC(glDeleteLists) (GLuint, GLsizei);
    VIZ_OPENGL_API void VIZGLFUNC(glDeleteTextures) (GLsizei, const GLuint*);
    VIZ_OPENGL_API void VIZGLFUNC(glDepthFunc) (GLenum);
    VIZ_OPENGL_API void VIZGLFUNC(glDepthRange) (GLclampd, GLclampd);
    VIZ_OPENGL_API void VIZGLFUNC(glDepthMask) (GLboolean);
    VIZ_OPENGL_API void VIZGLFUNC(glDisable) (GLenum);
    VIZ_OPENGL_API void VIZGLFUNC(glDrawArrays) (GLenum, GLint, GLsizei);
    VIZ_OPENGL_API void VIZGLFUNC(glDrawBuffer) (GLenum);
    VIZ_OPENGL_API void VIZGLFUNC(glDrawPixels) (GLsizei, GLsizei, GLenum, GLenum, const GLvoid*);
    VIZ_OPENGL_API void VIZGLFUNC(glEnable) (GLenum);
    VIZ_OPENGL_API void VIZGLFUNC(glEnd) ();
    VIZ_OPENGL_API void VIZGLFUNC(glEndList) ();
    VIZ_OPENGL_API void VIZGLFUNC(glFinish) ();
    VIZ_OPENGL_API void VIZGLFUNC(glFlush) ();
    VIZ_OPENGL_API void VIZGLFUNC(glFrontFace) (GLenum);
    VIZ_OPENGL_API GLuint VIZGLFUNC(glGenLists) (GLsizei);
    VIZ_OPENGL_API GLenum VIZGLFUNC(glGetError) (void);
    VIZ_OPENGL_API void VIZGLFUNC(glGetIntegerv) (GLenum, GLint*);
    VIZ_OPENGL_API const GLubyte* VIZGLFUNC(glGetString) (GLenum);
    VIZ_OPENGL_API void VIZGLFUNC(glHint) (GLenum, GLenum);
    VIZ_OPENGL_API void VIZGLFUNC(glLightf) (GLenum, GLenum, GLfloat);
    VIZ_OPENGL_API void VIZGLFUNC(glLightfv) (GLenum, GLenum, const GLfloat*);
    VIZ_OPENGL_API void VIZGLFUNC(glLightModel) (GLenum, GLfloat);
    VIZ_OPENGL_API void VIZGLFUNC(glLineStipple) (GLint, GLushort);
    VIZ_OPENGL_API void VIZGLFUNC(glLineWidth) (GLfloat);
    VIZ_OPENGL_API void VIZGLFUNC(glListBase) (GLuint);
    VIZ_OPENGL_API void VIZGLFUNC(glLoadIdentity) ();
    VIZ_OPENGL_API void VIZGLFUNC(glLoadMatrixf) (const GLfloat*);
    VIZ_OPENGL_API void VIZGLFUNC(glLogicOp) (GLenum);
    VIZ_OPENGL_API void VIZGLFUNC(glMaterialfv) (GLenum, GLenum, const GLfloat*);
    VIZ_OPENGL_API void VIZGLFUNC(glMatrixMode) (GLenum);
    VIZ_OPENGL_API void VIZGLFUNC(glMultMatrixf) (const GLfloat*);
    VIZ_OPENGL_API void VIZGLFUNC(glNewList) (GLuint, GLenum);
    VIZ_OPENGL_API void VIZGLFUNC(glNormal3f) (GLfloat, GLfloat, GLfloat);
    VIZ_OPENGL_API void VIZGLFUNC(glNormal3sv) (const GLshort*);
    VIZ_OPENGL_API void VIZGLFUNC(glNormalPointer) (GLenum, GLsizei, const GLvoid*);
    VIZ_OPENGL_API void VIZGLFUNC(glPixelStorei) (GLenum, GLint);
    VIZ_OPENGL_API void VIZGLFUNC(glPixelZoom) (GLfloat, GLfloat);
    VIZ_OPENGL_API void VIZGLFUNC(glPointSize) (GLfloat);
    VIZ_OPENGL_API void VIZGLFUNC(glPolygonMode) (GLenum, GLenum);
    VIZ_OPENGL_API void VIZGLFUNC(glPopMatrix) ();
    VIZ_OPENGL_API void VIZGLFUNC(glPushMatrix) ();
    VIZ_OPENGL_API void VIZGLFUNC(glPushName) (GLuint);
    VIZ_OPENGL_API void VIZGLFUNC(glPopName) ();
    VIZ_OPENGL_API void VIZGLFUNC(glInitNames) ();
    VIZ_OPENGL_API void VIZGLFUNC(glRasterPos2d) (GLdouble, GLdouble);
    VIZ_OPENGL_API void VIZGLFUNC(glRasterPos2dv) (const GLdouble*);
    VIZ_OPENGL_API void VIZGLFUNC(glRasterPos2f) (GLfloat, GLfloat);
    VIZ_OPENGL_API void VIZGLFUNC(glRasterPos2i) (GLint, GLint);
    VIZ_OPENGL_API void VIZGLFUNC(glRasterPos3f) (GLfloat, GLfloat, GLfloat);
    VIZ_OPENGL_API void VIZGLFUNC(glReadBuffer) (GLenum);
    VIZ_OPENGL_API void VIZGLFUNC(glReadPixels) (GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, GLvoid*);
    VIZ_OPENGL_API void VIZGLFUNC(glRectf) (GLfloat, GLfloat, GLfloat, GLfloat);
    VIZ_OPENGL_API void VIZGLFUNC(glRotatef) (GLfloat, GLfloat, GLfloat, GLfloat);
    VIZ_OPENGL_API void VIZGLFUNC(glSampleMask) (GLfloat, GLboolean);
    VIZ_OPENGL_API void VIZGLFUNC(glScalef) (GLfloat, GLfloat, GLfloat);
    VIZ_OPENGL_API void VIZGLFUNC(glScissor) (GLint, GLint, GLsizei, GLsizei);
    VIZ_OPENGL_API void VIZGLFUNC(glShadeModel) (GLenum);
    VIZ_OPENGL_API void VIZGLFUNC(glStencilFunc) (GLenum, GLint, GLuint);
    VIZ_OPENGL_API void VIZGLFUNC(glStencilMask) (GLuint);
    VIZ_OPENGL_API void VIZGLFUNC(glStencilOp) (GLenum, GLenum, GLenum);
    VIZ_OPENGL_API void VIZGLFUNC(glTexCoord2f) (GLfloat, GLfloat);
    VIZ_OPENGL_API void VIZGLFUNC(glTexCoord2sv) (const GLshort*);
    VIZ_OPENGL_API void VIZGLFUNC(glTexCoord2s) (GLshort, GLshort);
    VIZ_OPENGL_API void VIZGLFUNC(glTexCoordPointer) (GLint, GLenum, GLsizei, const GLvoid*);
    VIZ_OPENGL_API void VIZGLFUNC(glTexEnvfv) (GLenum, GLenum, const GLfloat*);
    VIZ_OPENGL_API void VIZGLFUNC(glGetTexEnvfv) (GLenum, GLenum, const GLfloat*);
    VIZ_OPENGL_API void VIZGLFUNC(glGetTexEnviv) (GLenum, GLenum, const GLint*);
    VIZ_OPENGL_API void VIZGLFUNC(glTexEnvf) (GLenum, GLenum, GLfloat);
    VIZ_OPENGL_API void VIZGLFUNC(glTexEnvi) (GLenum, GLenum, GLint);
    VIZ_OPENGL_API void VIZGLFUNC(glTexGenfv) (GLenum, GLenum, const GLfloat*);
    VIZ_OPENGL_API void VIZGLFUNC(glTexGeni) (GLenum, GLenum, GLint);
    VIZ_OPENGL_API void VIZGLFUNC(glTexImage2D) (GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const GLvoid*);
    VIZ_OPENGL_API void VIZGLFUNC(glTexParameterf) (GLenum, GLenum, GLfloat);
    VIZ_OPENGL_API void VIZGLFUNC(glTexParameteri) (GLenum, GLenum, GLint);
    VIZ_OPENGL_API void VIZGLFUNC(glTexSubImage2D) (GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const GLvoid*);
    VIZ_OPENGL_API void VIZGLFUNC(glTranslatef) (GLfloat, GLfloat, GLfloat);
    VIZ_OPENGL_API void VIZGLFUNC(glVertex2f) (GLfloat, GLfloat);
    VIZ_OPENGL_API void VIZGLFUNC(glVertex2i) (GLint, GLint);
    VIZ_OPENGL_API void VIZGLFUNC(glVertex3f) (GLfloat, GLfloat, GLfloat);
    VIZ_OPENGL_API void VIZGLFUNC(glVertex3fv) (const GLfloat*);
    VIZ_OPENGL_API void VIZGLFUNC(glVertexPointer) (GLint, GLenum, GLsizei, const GLvoid*);
    VIZ_OPENGL_API void VIZGLFUNC(glViewport) (GLint, GLint, GLsizei, GLsizei);
    VIZ_OPENGL_API void VIZGLFUNC(glPopAttrib) ();
    VIZ_OPENGL_API void VIZGLFUNC(glPushAttrib) (GLbitfield);
    VIZ_OPENGL_API void VIZGLFUNC(glEnableClientState) (GLenum);
    VIZ_OPENGL_API void VIZGLFUNC(glDisableClientState) (GLenum);
    VIZ_OPENGL_API void VIZGLFUNC(glArrayElement) (GLint);
    VIZ_OPENGL_API void VIZGLFUNC(glDrawElements) (GLenum, GLsizei, GLenum, const GLvoid*);
    VIZ_OPENGL_API void VIZGLFUNC(glActiveTexture) (int unit);
    VIZ_OPENGL_API void VIZGLFUNC(glClientActiveTexture) (int unit);

#ifdef _WINNT
    VIZ_OPENGL_API int VIZGLFUNC(gluBuild2DMipmaps) (GLenum, GLint, GLint, GLint, GLenum, GLenum, const void*);
    VIZ_OPENGL_API void VIZGLFUNC(gluDeleteTess) (GLUtesselator*);
    VIZ_OPENGL_API const GLubyte* VIZGLFUNC(gluErrorString) (GLenum);
    VIZ_OPENGL_API GLUquadric* VIZGLFUNC(gluNewQuadric) ();
    VIZ_OPENGL_API GLUtesselator* VIZGLFUNC(gluNewTess) ();
    VIZ_OPENGL_API void VIZGLFUNC(gluOrtho2D) (GLdouble, GLdouble, GLdouble, GLdouble);
    VIZ_OPENGL_API void VIZGLFUNC(gluPerspective) (GLdouble, GLdouble, GLdouble, GLdouble);
    VIZ_OPENGL_API void VIZGLFUNC(gluQuadricDrawStyle) (GLUquadric*, GLenum);
    VIZ_OPENGL_API int VIZGLFUNC(gluScaleImage) (GLenum, GLint, GLint, GLenum, const void*, GLint, GLint, GLenum, void*);
    VIZ_OPENGL_API void VIZGLFUNC(gluSphere) (GLUquadric*, GLdouble, GLint, GLint);
    VIZ_OPENGL_API void VIZGLFUNC(gluTessBeginContour) (GLUtesselator*);
    VIZ_OPENGL_API void VIZGLFUNC(gluTessBeginPolygon) (GLUtesselator*, void*);
    VIZ_OPENGL_API void VIZGLFUNC(gluTessCallback) (GLUtesselator*, GLenum, long/*void (CALLBACK*)()*/);
    VIZ_OPENGL_API void VIZGLFUNC(gluTessEndContour) (GLUtesselator*);
    VIZ_OPENGL_API void VIZGLFUNC(gluTessEndPolygon) (GLUtesselator*);
    VIZ_OPENGL_API void VIZGLFUNC(gluTessVertex) (GLUtesselator*, GLdouble*, void*);
    VIZ_OPENGL_API int VIZGLFUNC(gluUnProject) (GLdouble, GLdouble, GLdouble, const GLdouble*, const GLdouble*, const GLint*, GLdouble*, GLdouble*, GLdouble*);
    VIZ_OPENGL_API int VIZGLFUNC(gluProject) (GLdouble, GLdouble, GLdouble, const GLdouble*, const GLdouble*, const GLint*, GLdouble*, GLdouble*, GLdouble*);
#endif
#ifdef __cplusplus
};
#endif

#endif

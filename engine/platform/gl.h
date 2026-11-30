// OpenGL-Kopfdatei für alle Plattformen. Ziel ist OpenGL 2.1 / GLSL 1.20 (docs/engine.md); alles über 1.1
// holt der Renderer per platform::gl_proc. Die Kopfdateien der Systeme kennen oft nur 1.1 (Windows).
#pragma once

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <GL/gl.h>
#elif defined(__APPLE__)
#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

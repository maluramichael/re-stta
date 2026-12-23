// OpenGL-2.1-Funktionen über 1.1: Funktionszeiger, Laden über platform::gl_proc, Versionsprüfung, Shader und
// Programme übersetzen mit Fehlerlog (docs/engine/renderer.md 4.1, 4.2, Arbeitspaket R1; architektur.md 10).
//
// Regeln: Ziel ist OpenGL 2.1 / GLSL 1.20 (XP-Testrechner: GeForce 7800 GTX, 2.1.2). Funktionen bis 1.1 kommen direkt
// aus der GL-Bibliothek (platform/gl.h), alles darüber steht in GlApi und wird beim Laden geprüft. Keine Funktion über
// 2.1; Erweiterungen nur mit Prüfung und Ersatzweg. Nur engine/render/gl_*.cpp ruft OpenGL.
#pragma once

#include "core/result.h"
#include "platform/gl.h"

#include <cstddef>
#include <string>

// Konstanten über 1.1. Die Kopfdateien der Systeme kennen oft nur 1.1 (Windows), andere bringen sie mit.
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F  // 1.2
#endif
#ifndef GL_TEXTURE_MAX_LEVEL
#define GL_TEXTURE_MAX_LEVEL 0x813D  // 1.2
#endif
#ifndef GL_ARRAY_BUFFER
#define GL_ARRAY_BUFFER 0x8892  // 1.5
#endif
#ifndef GL_ELEMENT_ARRAY_BUFFER
#define GL_ELEMENT_ARRAY_BUFFER 0x8893  // 1.5
#endif
#ifndef GL_STREAM_DRAW
#define GL_STREAM_DRAW 0x88E0  // 1.5
#endif
#ifndef GL_FRAGMENT_SHADER
#define GL_FRAGMENT_SHADER 0x8B30  // 2.0
#endif
#ifndef GL_VERTEX_SHADER
#define GL_VERTEX_SHADER 0x8B31  // 2.0
#endif
#ifndef GL_COMPILE_STATUS
#define GL_COMPILE_STATUS 0x8B81  // 2.0
#endif
#ifndef GL_LINK_STATUS
#define GL_LINK_STATUS 0x8B82  // 2.0
#endif
#ifndef GL_INFO_LOG_LENGTH
#define GL_INFO_LOG_LENGTH 0x8B84  // 2.0
#endif
#ifndef GL_SHADING_LANGUAGE_VERSION
#define GL_SHADING_LANGUAGE_VERSION 0x8B8C  // 2.0
#endif

#if defined(_WIN32)
#define RESTTA_GL_CALL __stdcall
#else
#define RESTTA_GL_CALL
#endif

namespace restta::render {

// Version aus GL_VERSION bzw. GL_SHADING_LANGUAGE_VERSION ("2.1.2", "4.6.0 NVIDIA 566.36", "1.20 NVIDIA via Cg
// compiler"). Unlesbar: 0.0.
struct GlVersion {
    int major = 0;
    int minor = 0;
    bool at_least(int ma, int mi) const { return major > ma || (major == ma && minor >= mi); }
};
GlVersion parse_gl_version(const char* text);

// Zeiger auf die Funktionen über 1.1, die der Renderer nutzt. Namen ohne "gl", Typen wie in glext.h.
struct GlApi {
    // 1.5: Pufferobjekte
    void(RESTTA_GL_CALL* GenBuffers)(GLsizei n, GLuint* buffers) = nullptr;
    void(RESTTA_GL_CALL* DeleteBuffers)(GLsizei n, const GLuint* buffers) = nullptr;
    void(RESTTA_GL_CALL* BindBuffer)(GLenum target, GLuint buffer) = nullptr;
    void(RESTTA_GL_CALL* BufferData)(GLenum target, std::ptrdiff_t size, const void* data, GLenum usage) = nullptr;
    // 2.0: Shader und Programme
    GLuint(RESTTA_GL_CALL* CreateShader)(GLenum type) = nullptr;
    void(RESTTA_GL_CALL* ShaderSource)(GLuint shader, GLsizei count, const char* const* strings,
                                       const GLint* lengths) = nullptr;
    void(RESTTA_GL_CALL* CompileShader)(GLuint shader) = nullptr;
    void(RESTTA_GL_CALL* GetShaderiv)(GLuint shader, GLenum pname, GLint* params) = nullptr;
    void(RESTTA_GL_CALL* GetShaderInfoLog)(GLuint shader, GLsizei size, GLsizei* length, char* log) = nullptr;
    void(RESTTA_GL_CALL* DeleteShader)(GLuint shader) = nullptr;
    GLuint(RESTTA_GL_CALL* CreateProgram)() = nullptr;
    void(RESTTA_GL_CALL* AttachShader)(GLuint program, GLuint shader) = nullptr;
    void(RESTTA_GL_CALL* DetachShader)(GLuint program, GLuint shader) = nullptr;
    void(RESTTA_GL_CALL* BindAttribLocation)(GLuint program, GLuint index, const char* name) = nullptr;
    void(RESTTA_GL_CALL* LinkProgram)(GLuint program) = nullptr;
    void(RESTTA_GL_CALL* GetProgramiv)(GLuint program, GLenum pname, GLint* params) = nullptr;
    void(RESTTA_GL_CALL* GetProgramInfoLog)(GLuint program, GLsizei size, GLsizei* length, char* log) = nullptr;
    void(RESTTA_GL_CALL* UseProgram)(GLuint program) = nullptr;
    void(RESTTA_GL_CALL* DeleteProgram)(GLuint program) = nullptr;
    GLint(RESTTA_GL_CALL* GetUniformLocation)(GLuint program, const char* name) = nullptr;
    void(RESTTA_GL_CALL* Uniform1i)(GLint location, GLint v0) = nullptr;
    void(RESTTA_GL_CALL* Uniform2f)(GLint location, GLfloat v0, GLfloat v1) = nullptr;
    void(RESTTA_GL_CALL* Uniform3f)(GLint location, GLfloat v0, GLfloat v1, GLfloat v2) = nullptr;
    // NOLINTBEGIN(readability-identifier-naming): named like the GL functions, as their neighbours
    void(RESTTA_GL_CALL* Uniform4f)(GLint location, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3) = nullptr;
    void(RESTTA_GL_CALL* ActiveTexture)(GLenum texture) = nullptr;
    // NOLINTEND(readability-identifier-naming)
    void(RESTTA_GL_CALL* EnableVertexAttribArray)(GLuint index) = nullptr;
    void(RESTTA_GL_CALL* DisableVertexAttribArray)(GLuint index) = nullptr;
    void(RESTTA_GL_CALL* VertexAttribPointer)(GLuint index, GLint size, GLenum type, GLboolean normalized,
                                              GLsizei stride, const void* pointer) = nullptr;

    // Was der Treiber meldet (nach load gefüllt).
    std::string vendor, renderer, version_text, glsl_text;
    GlVersion version, glsl;
};

// Prüft die Version und lädt alle Zeiger. Verlangt OpenGL 2.1, oder 2.0 mit GLSL 1.20. Schreibt Version,
// Renderer und GLSL ins Log, bei Fehlern den Grund (fehlende Funktionen einzeln). Erst nach Window::open aufrufen.
Status load_gl_api(GlApi& gl);

// Übersetzt einen Shader (GL_VERTEX_SHADER oder GL_FRAGMENT_SHADER). Fehlertext mit Infolog des Treibers; eine
// Warnung im Infolog bei Erfolg geht ins Log. name nur fürs Log.
Result<GLuint> compile_shader(const GlApi& gl, GLenum type, const char* source, const char* name);

// Bindet die Attribute (Name an Index, Ende mit nullptr) und linkt. Die Shader bleiben angehängt bis delete_program.
struct GlAttribBinding {
    const char* name;
    GLuint index;
};
Result<GLuint> link_program(const GlApi& gl, GLuint vertex_shader, GLuint fragment_shader,
                            const GlAttribBinding* attribs, const char* name);

// Liest glGetError aus, bis nichts mehr kommt, und schreibt jeden Fehler mit where ins Log. true, wenn keiner da war.
bool check_gl_errors(const char* where);

}  // namespace restta::render

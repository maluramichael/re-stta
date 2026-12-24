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

#if defined(_WIN32)
#define RESTTA_GL_CALL __stdcall
#else
#define RESTTA_GL_CALL
#endif

namespace restta::render {

// Konstanten über 1.1 als eigene Namen: Die Kopfdateien der Systeme kennen oft nur 1.1 (Windows), andere bringen
// sie als Makros GL_... mit.
inline constexpr GLenum kGlClampToEdge = 0x812F;             // GL_CLAMP_TO_EDGE (1.2)
inline constexpr GLenum kGlTextureMaxLevel = 0x813D;         // GL_TEXTURE_MAX_LEVEL (1.2)
inline constexpr GLenum kGlArrayBuffer = 0x8892;             // GL_ARRAY_BUFFER (1.5)
inline constexpr GLenum kGlElementArrayBuffer = 0x8893;      // GL_ELEMENT_ARRAY_BUFFER (1.5)
inline constexpr GLenum kGlStreamDraw = 0x88E0;              // GL_STREAM_DRAW (1.5)
inline constexpr GLenum kGlStaticDraw = 0x88E4;              // GL_STATIC_DRAW (1.5)
inline constexpr GLenum kGlFragmentShader = 0x8B30;          // GL_FRAGMENT_SHADER (2.0)
inline constexpr GLenum kGlVertexShader = 0x8B31;            // GL_VERTEX_SHADER (2.0)
inline constexpr GLenum kGlCompileStatus = 0x8B81;           // GL_COMPILE_STATUS (2.0)
inline constexpr GLenum kGlLinkStatus = 0x8B82;              // GL_LINK_STATUS (2.0)
inline constexpr GLenum kGlInfoLogLength = 0x8B84;           // GL_INFO_LOG_LENGTH (2.0)
inline constexpr GLenum kGlShadingLanguageVersion = 0x8B8C;  // GL_SHADING_LANGUAGE_VERSION (2.0)

// Version aus GL_VERSION bzw. GL_SHADING_LANGUAGE_VERSION ("2.1.2", "4.6.0 NVIDIA 566.36", "1.20 NVIDIA via Cg
// compiler"). Unlesbar: 0.0.
struct GlVersion {
    int major = 0;
    int minor = 0;
    bool at_least(int ma, int mi) const { return major > ma || (major == ma && minor >= mi); }
};
GlVersion parse_gl_version(const char* text);

// Zeiger auf die Funktionen über 1.1, die der Renderer nutzt. Namen ohne "gl" in snake_case (glGenBuffers:
// gen_buffers), Typen wie in glext.h.
struct GlApi {
    // 1.5: Pufferobjekte
    void(RESTTA_GL_CALL* gen_buffers)(GLsizei n, GLuint* buffers) = nullptr;
    void(RESTTA_GL_CALL* delete_buffers)(GLsizei n, const GLuint* buffers) = nullptr;
    void(RESTTA_GL_CALL* bind_buffer)(GLenum target, GLuint buffer) = nullptr;
    void(RESTTA_GL_CALL* buffer_data)(GLenum target, std::ptrdiff_t size, const void* data, GLenum usage) = nullptr;
    // 2.0: Shader und Programme
    GLuint(RESTTA_GL_CALL* create_shader)(GLenum type) = nullptr;
    void(RESTTA_GL_CALL* shader_source)(GLuint shader, GLsizei count, const char* const* strings,
                                        const GLint* lengths) = nullptr;
    void(RESTTA_GL_CALL* compile_shader)(GLuint shader) = nullptr;
    void(RESTTA_GL_CALL* get_shaderiv)(GLuint shader, GLenum pname, GLint* params) = nullptr;
    void(RESTTA_GL_CALL* get_shader_info_log)(GLuint shader, GLsizei size, GLsizei* length, char* log) = nullptr;
    void(RESTTA_GL_CALL* delete_shader)(GLuint shader) = nullptr;
    GLuint(RESTTA_GL_CALL* create_program)() = nullptr;
    void(RESTTA_GL_CALL* attach_shader)(GLuint program, GLuint shader) = nullptr;
    void(RESTTA_GL_CALL* detach_shader)(GLuint program, GLuint shader) = nullptr;
    void(RESTTA_GL_CALL* bind_attrib_location)(GLuint program, GLuint index, const char* name) = nullptr;
    void(RESTTA_GL_CALL* link_program)(GLuint program) = nullptr;
    void(RESTTA_GL_CALL* get_programiv)(GLuint program, GLenum pname, GLint* params) = nullptr;
    void(RESTTA_GL_CALL* get_program_info_log)(GLuint program, GLsizei size, GLsizei* length, char* log) = nullptr;
    void(RESTTA_GL_CALL* use_program)(GLuint program) = nullptr;
    void(RESTTA_GL_CALL* delete_program)(GLuint program) = nullptr;
    GLint(RESTTA_GL_CALL* get_uniform_location)(GLuint program, const char* name) = nullptr;
    void(RESTTA_GL_CALL* uniform1i)(GLint location, GLint v0) = nullptr;
    void(RESTTA_GL_CALL* uniform2f)(GLint location, GLfloat v0, GLfloat v1) = nullptr;
    void(RESTTA_GL_CALL* uniform3f)(GLint location, GLfloat v0, GLfloat v1, GLfloat v2) = nullptr;
    void(RESTTA_GL_CALL* uniform4f)(GLint location, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3) = nullptr;
    void(RESTTA_GL_CALL* active_texture)(GLenum texture) = nullptr;
    void(RESTTA_GL_CALL* enable_vertex_attrib_array)(GLuint index) = nullptr;
    void(RESTTA_GL_CALL* disable_vertex_attrib_array)(GLuint index) = nullptr;
    void(RESTTA_GL_CALL* vertex_attrib_pointer)(GLuint index, GLint size, GLenum type, GLboolean normalized,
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
struct GlShaderPair {
    GLuint vertex = 0;
    GLuint fragment = 0;
};
Result<GLuint> link_program(const GlApi& gl, GlShaderPair shaders, const GlAttribBinding* attribs, const char* name);

// Shaderpaar mit Attributen; name fürs Log: Shader "<name>.vert" und "<name>.frag", Programm "<name>".
struct GlProgramSource {
    const char* vertex = nullptr;
    const char* fragment = nullptr;
    const GlAttribBinding* attribs = nullptr;
    const char* name = "";
};
struct GlProgram {
    GLuint program = 0;
    GlShaderPair shaders;
};
// compile_shader für beide Shader, dann link_program. Bei einem Fehler sind die schon übersetzten Shader wieder
// gelöscht.
Result<GlProgram> build_program(const GlApi& gl, const GlProgramSource& source);

// Liest glGetError aus, bis nichts mehr kommt, und schreibt jeden Fehler mit where ins Log. true, wenn keiner da war.
bool check_gl_errors(const char* where);

}  // namespace restta::render

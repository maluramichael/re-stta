// OpenGL-Funktionen über 1.1 laden, Version prüfen, Shader übersetzen (gl_api.h).
#include "render/gl_api.h"

#include "core/log.h"
#include "platform/platform.h"

#include <string>
#include <vector>

namespace restta::render {

namespace {

const char* gl_string(GLenum name) {
    const GLubyte* s = glGetString(name);
    return s ? reinterpret_cast<const char*>(s) : "";
}

// Lädt einen Zeiger; fehlt die Funktion, kommt der Name in missing.
template <typename Fn>
void load(Fn& fn, const char* name, std::string& missing) {
    fn = reinterpret_cast<Fn>(platform::gl_proc(name));
    if (!fn) {
        if (!missing.empty()) missing += ", ";
        missing += name;
    }
}

const char* gl_error_name(GLenum e) {
    switch (e) {
        case GL_INVALID_ENUM:
            return "GL_INVALID_ENUM";
        case GL_INVALID_VALUE:
            return "GL_INVALID_VALUE";
        case GL_INVALID_OPERATION:
            return "GL_INVALID_OPERATION";
        case GL_STACK_OVERFLOW:
            return "GL_STACK_OVERFLOW";
        case GL_STACK_UNDERFLOW:
            return "GL_STACK_UNDERFLOW";
        case GL_OUT_OF_MEMORY:
            return "GL_OUT_OF_MEMORY";
        default:
            return "?";
    }
}

// Infolog als Text, ohne abschließende Zeilenumbrüche.
std::string trim_log(std::vector<char>& buf, GLsizei len) {
    std::string s(buf.data(), len > 0 ? static_cast<size_t>(len) : 0);
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ' || s.back() == '\0')) s.pop_back();
    return s;
}

}  // namespace

GlVersion parse_gl_version(const char* text) {
    GlVersion v;
    if (!text) return v;
    const char* p = text;
    while (*p && (*p < '0' || *p > '9')) ++p;  // z.B. "OpenGL ES 2.0" oder führende Leerzeichen
    if (!*p) return v;
    int major = 0;
    while (*p >= '0' && *p <= '9') major = major * 10 + (*p++ - '0');
    if (*p != '.') return v;
    ++p;
    if (*p < '0' || *p > '9') return v;
    int minor = 0;
    while (*p >= '0' && *p <= '9') minor = minor * 10 + (*p++ - '0');
    v.major = major;
    v.minor = minor;
    return v;
}

Status load_gl_api(GlApi& gl) {
    gl = GlApi{};
    gl.vendor = gl_string(GL_VENDOR);
    gl.renderer = gl_string(GL_RENDERER);
    gl.version_text = gl_string(GL_VERSION);
    gl.version = parse_gl_version(gl.version_text.c_str());
    log::info("OpenGL-Version %s | %s | %s", gl.version_text.c_str(), gl.renderer.c_str(), gl.vendor.c_str());
    if (gl.version_text.empty()) {
        log::error("OpenGL: kein Kontext (glGetString(GL_VERSION) leer)");
        return Error{"kein OpenGL-Kontext"};
    }
    // GL_SHADING_LANGUAGE_VERSION gibt es erst ab 2.0; vorher wäre die Abfrage GL_INVALID_ENUM.
    if (gl.version.at_least(2, 0)) {
        gl.glsl_text = gl_string(GL_SHADING_LANGUAGE_VERSION);
        gl.glsl = parse_gl_version(gl.glsl_text.c_str());
        log::info("GLSL %s", gl.glsl_text.c_str());
    }
    for (int i = 0; i < 32 && glGetError() != GL_NO_ERROR; ++i) {
    }

    // Verlangt: 2.1, oder 2.0 mit GLSL 1.20 (alle Shader sind #version 120).
    const bool ok_version = gl.version.at_least(2, 1) || (gl.version.at_least(2, 0) && gl.glsl.at_least(1, 20));
    if (!ok_version) {
        log::error("OpenGL %d.%d mit GLSL %d.%02d reicht nicht: verlangt 2.1 oder 2.0 mit GLSL 1.20", gl.version.major,
                   gl.version.minor, gl.glsl.major, gl.glsl.minor);
        return Error{"OpenGL 2.1 fehlt"};
    }

    std::string missing;
    load(gl.GenBuffers, "glGenBuffers", missing);
    load(gl.DeleteBuffers, "glDeleteBuffers", missing);
    load(gl.BindBuffer, "glBindBuffer", missing);
    load(gl.BufferData, "glBufferData", missing);
    load(gl.CreateShader, "glCreateShader", missing);
    load(gl.ShaderSource, "glShaderSource", missing);
    load(gl.CompileShader, "glCompileShader", missing);
    load(gl.GetShaderiv, "glGetShaderiv", missing);
    load(gl.GetShaderInfoLog, "glGetShaderInfoLog", missing);
    load(gl.DeleteShader, "glDeleteShader", missing);
    load(gl.CreateProgram, "glCreateProgram", missing);
    load(gl.AttachShader, "glAttachShader", missing);
    load(gl.DetachShader, "glDetachShader", missing);
    load(gl.BindAttribLocation, "glBindAttribLocation", missing);
    load(gl.LinkProgram, "glLinkProgram", missing);
    load(gl.GetProgramiv, "glGetProgramiv", missing);
    load(gl.GetProgramInfoLog, "glGetProgramInfoLog", missing);
    load(gl.UseProgram, "glUseProgram", missing);
    load(gl.DeleteProgram, "glDeleteProgram", missing);
    load(gl.GetUniformLocation, "glGetUniformLocation", missing);
    load(gl.Uniform1i, "glUniform1i", missing);
    load(gl.Uniform2f, "glUniform2f", missing);
    load(gl.Uniform3f, "glUniform3f", missing);
    load(gl.Uniform4f, "glUniform4f", missing);
    load(gl.ActiveTexture, "glActiveTexture", missing);
    load(gl.EnableVertexAttribArray, "glEnableVertexAttribArray", missing);
    load(gl.DisableVertexAttribArray, "glDisableVertexAttribArray", missing);
    load(gl.VertexAttribPointer, "glVertexAttribPointer", missing);
    if (!missing.empty()) {
        log::error("OpenGL: Funktionen fehlen trotz Version %d.%d: %s", gl.version.major, gl.version.minor,
                   missing.c_str());
        return Error{"OpenGL-Funktionen fehlen: " + missing};
    }
    return Ok{};
}

Result<GLuint> compile_shader(const GlApi& gl, GLenum type, const char* source, const char* name) {
    const GLuint sh = gl.CreateShader(type);
    if (!sh) {
        log::error("Shader %s: glCreateShader fehlgeschlagen", name);
        return Error{std::string("glCreateShader ") + name};
    }
    gl.ShaderSource(sh, 1, &source, nullptr);
    gl.CompileShader(sh);
    GLint ok = 0, len = 0;
    gl.GetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    gl.GetShaderiv(sh, GL_INFO_LOG_LENGTH, &len);
    std::string info;
    if (len > 1) {
        std::vector<char> buf(static_cast<size_t>(len) + 1, '\0');
        GLsizei got = 0;
        gl.GetShaderInfoLog(sh, len, &got, buf.data());
        info = trim_log(buf, got);
    }
    if (!ok) {
        log::error("Shader %s übersetzt nicht: %s", name, info.c_str());
        gl.DeleteShader(sh);
        return Error{std::string("Shader ") + name + ": " + info};
    }
    if (!info.empty()) log::info("Shader %s: %s", name, info.c_str());
    return sh;
}

Result<GLuint> link_program(const GlApi& gl, GLuint vertex_shader, GLuint fragment_shader,
                            const GlAttribBinding* attribs, const char* name) {
    const GLuint prog = gl.CreateProgram();
    if (!prog) {
        log::error("Programm %s: glCreateProgram fehlgeschlagen", name);
        return Error{std::string("glCreateProgram ") + name};
    }
    gl.AttachShader(prog, vertex_shader);
    gl.AttachShader(prog, fragment_shader);
    for (const GlAttribBinding* a = attribs; a && a->name; ++a) gl.BindAttribLocation(prog, a->index, a->name);
    gl.LinkProgram(prog);
    GLint ok = 0, len = 0;
    gl.GetProgramiv(prog, GL_LINK_STATUS, &ok);
    gl.GetProgramiv(prog, GL_INFO_LOG_LENGTH, &len);
    std::string info;
    if (len > 1) {
        std::vector<char> buf(static_cast<size_t>(len) + 1, '\0');
        GLsizei got = 0;
        gl.GetProgramInfoLog(prog, len, &got, buf.data());
        info = trim_log(buf, got);
    }
    if (!ok) {
        log::error("Programm %s linkt nicht: %s", name, info.c_str());
        gl.DetachShader(prog, vertex_shader);
        gl.DetachShader(prog, fragment_shader);
        gl.DeleteProgram(prog);
        return Error{std::string("Programm ") + name + ": " + info};
    }
    if (!info.empty()) log::info("Programm %s: %s", name, info.c_str());
    return prog;
}

bool check_gl_errors(const char* where) {
    bool clean = true;
    for (int i = 0; i < 32; ++i) {  // Obergrenze: ohne Kontext liefert glGetError unter Umständen immer wieder Fehler
        const GLenum e = glGetError();
        if (e == GL_NO_ERROR) break;
        log::error("OpenGL-Fehler %s (0x%04x) bei %s", gl_error_name(e), static_cast<unsigned>(e), where);
        clean = false;
    }
    return clean;
}

}  // namespace restta::render

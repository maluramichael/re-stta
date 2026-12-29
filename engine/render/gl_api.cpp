// OpenGL-Funktionen über 1.1 laden, Version prüfen, Shader übersetzen (gl_api.h).
#include "render/gl_api.h"
#include "render/opengl_message.h"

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

namespace {

// Treiberangaben lesen und die Version prüfen: verlangt 2.1, oder 2.0 mit GLSL 1.20 (alle Shader sind #version 120).
Status read_version(GlApi& gl) {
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
        gl.glsl_text = gl_string(kGlShadingLanguageVersion);
        gl.glsl = parse_gl_version(gl.glsl_text.c_str());
        log::info("GLSL %s", gl.glsl_text.c_str());
    }
    for (int i = 0; i < 32 && glGetError() != GL_NO_ERROR; ++i) {
    }

    const bool ok_version = gl.version.at_least(2, 1) || (gl.version.at_least(2, 0) && gl.glsl.at_least(1, 20));
    if (!ok_version) {
        log::error("OpenGL %d.%d mit GLSL %d.%02d reicht nicht: verlangt 2.1 oder 2.0 mit GLSL 1.20", gl.version.major,
                   gl.version.minor, gl.glsl.major, gl.glsl.minor);
        return Error{std::string(kOldOpenGlError)};
    }
    return Ok{};
}

// Alle Zeiger laden; Rückgabe: Namen der fehlenden Funktionen, leer wenn alle da sind.
std::string load_functions(GlApi& gl) {
    std::string missing;
    load(gl.gen_buffers, "glGenBuffers", missing);
    load(gl.delete_buffers, "glDeleteBuffers", missing);
    load(gl.bind_buffer, "glBindBuffer", missing);
    load(gl.buffer_data, "glBufferData", missing);
    load(gl.create_shader, "glCreateShader", missing);
    load(gl.shader_source, "glShaderSource", missing);
    load(gl.compile_shader, "glCompileShader", missing);
    load(gl.get_shaderiv, "glGetShaderiv", missing);
    load(gl.get_shader_info_log, "glGetShaderInfoLog", missing);
    load(gl.delete_shader, "glDeleteShader", missing);
    load(gl.create_program, "glCreateProgram", missing);
    load(gl.attach_shader, "glAttachShader", missing);
    load(gl.detach_shader, "glDetachShader", missing);
    load(gl.bind_attrib_location, "glBindAttribLocation", missing);
    load(gl.link_program, "glLinkProgram", missing);
    load(gl.get_programiv, "glGetProgramiv", missing);
    load(gl.get_program_info_log, "glGetProgramInfoLog", missing);
    load(gl.use_program, "glUseProgram", missing);
    load(gl.delete_program, "glDeleteProgram", missing);
    load(gl.get_uniform_location, "glGetUniformLocation", missing);
    load(gl.uniform1i, "glUniform1i", missing);
    load(gl.uniform2f, "glUniform2f", missing);
    load(gl.uniform3f, "glUniform3f", missing);
    load(gl.uniform4f, "glUniform4f", missing);
    load(gl.active_texture, "glActiveTexture", missing);
    load(gl.enable_vertex_attrib_array, "glEnableVertexAttribArray", missing);
    load(gl.disable_vertex_attrib_array, "glDisableVertexAttribArray", missing);
    load(gl.vertex_attrib_pointer, "glVertexAttribPointer", missing);
    return missing;
}

}  // namespace

Status load_gl_api(GlApi& gl) {
    gl = GlApi{};
    if (Status st = read_version(gl); !st) return st;
    const std::string missing = load_functions(gl);
    if (!missing.empty()) {
        log::error("OpenGL: Funktionen fehlen trotz Version %d.%d: %s", gl.version.major, gl.version.minor,
                   missing.c_str());
        return Error{"OpenGL-Funktionen fehlen: " + missing};
    }
    return Ok{};
}

Result<GLuint> compile_shader(const GlApi& gl, GLenum type, const char* source, const char* name) {
    const GLuint sh = gl.create_shader(type);
    if (!sh) {
        log::error("Shader %s: glCreateShader fehlgeschlagen", name);
        return Error{std::string("glCreateShader ") + name};
    }
    gl.shader_source(sh, 1, &source, nullptr);
    gl.compile_shader(sh);
    GLint ok = 0, len = 0;
    gl.get_shaderiv(sh, kGlCompileStatus, &ok);
    gl.get_shaderiv(sh, kGlInfoLogLength, &len);
    std::string info;
    if (len > 1) {
        std::vector<char> buf(static_cast<size_t>(len) + 1, '\0');
        GLsizei got = 0;
        gl.get_shader_info_log(sh, len, &got, buf.data());
        info = trim_log(buf, got);
    }
    if (!ok) {
        log::error("Shader %s übersetzt nicht: %s", name, info.c_str());
        gl.delete_shader(sh);
        return Error{std::string("Shader ") + name + ": " + info};
    }
    if (!info.empty()) log::info("Shader %s: %s", name, info.c_str());
    return sh;
}

Result<GLuint> link_program(const GlApi& gl, GlShaderPair shaders, const GlAttribBinding* attribs, const char* name) {
    const GLuint prog = gl.create_program();
    if (!prog) {
        log::error("Programm %s: glCreateProgram fehlgeschlagen", name);
        return Error{std::string("glCreateProgram ") + name};
    }
    gl.attach_shader(prog, shaders.vertex);
    gl.attach_shader(prog, shaders.fragment);
    for (const GlAttribBinding* a = attribs; a && a->name; ++a) gl.bind_attrib_location(prog, a->index, a->name);
    gl.link_program(prog);
    GLint ok = 0, len = 0;
    gl.get_programiv(prog, kGlLinkStatus, &ok);
    gl.get_programiv(prog, kGlInfoLogLength, &len);
    std::string info;
    if (len > 1) {
        std::vector<char> buf(static_cast<size_t>(len) + 1, '\0');
        GLsizei got = 0;
        gl.get_program_info_log(prog, len, &got, buf.data());
        info = trim_log(buf, got);
    }
    if (!ok) {
        log::error("Programm %s linkt nicht: %s", name, info.c_str());
        gl.detach_shader(prog, shaders.vertex);
        gl.detach_shader(prog, shaders.fragment);
        gl.delete_program(prog);
        return Error{std::string("Programm ") + name + ": " + info};
    }
    if (!info.empty()) log::info("Programm %s: %s", name, info.c_str());
    return prog;
}

Result<GlProgram> build_program(const GlApi& gl, const GlProgramSource& source) {
    const std::string name = source.name;
    auto vs = compile_shader(gl, kGlVertexShader, source.vertex, (name + ".vert").c_str());
    if (!vs) return Error{vs.error()};
    auto fs = compile_shader(gl, kGlFragmentShader, source.fragment, (name + ".frag").c_str());
    if (!fs) {
        gl.delete_shader(*vs);
        return Error{fs.error()};
    }
    auto prog = link_program(gl, GlShaderPair{*vs, *fs}, source.attribs, source.name);
    if (!prog) {
        gl.delete_shader(*vs);
        gl.delete_shader(*fs);
        return Error{prog.error()};
    }
    return GlProgram{*prog, GlShaderPair{*vs, *fs}};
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

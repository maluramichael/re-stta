// GL-Teil des Renderers (gl_backend.h).
#include "render/gl_backend.h"

#include "core/log.h"

#include <algorithm>
#include <cstddef>

namespace restta::render {

namespace {

// ScreenVertex geht unverändert in den VBO (32 Byte wie FVF 0x1c4 des Originals).
static_assert(sizeof(ScreenVertex) == 32, "ScreenVertex: 32 Byte erwartet");
static_assert(offsetof(ScreenVertex, x) == 0 && offsetof(ScreenVertex, depth) == 8 && offsetof(ScreenVertex, rhw) == 12,
              "ScreenVertex: Position x, y, depth, rhw am Stück");
static_assert(offsetof(ScreenVertex, colour) == 16 && offsetof(ScreenVertex, fog) == 20, "ScreenVertex: Farbe, Nebel");
static_assert(offsetof(ScreenVertex, u) == 24 && offsetof(ScreenVertex, v) == 28, "ScreenVertex: UV");

enum Attrib : GLuint { kAttrPos = 0, kAttrColour = 1, kAttrFog = 2, kAttrUv = 3 };

// Vertex-Shader: Bildschirmpixel (Direct3D 7, Pixelmitte ganzzahlig, y nach unten) in den Clip-Raum, geteilt durch
// rhw, damit GL perspektivisch richtig interpoliert wie Direct3D bei XYZRHW (renderer.md 4.2). Gleiche Rechnung auf
// der CPU: screen_to_clip in blend_state.cpp. Farbe kommt als Bytes B, G, R, A (Argb im Speicher), darum .zyxw.
const char* const kVertexShader = R"(#version 120
attribute vec4 a_pos;      // x, y, depth, rhw
attribute vec4 a_colour;   // B, G, R, A
attribute float a_fog;     // 1 = kein Nebel, 0 = ganz Nebelfarbe
attribute vec2 a_uv;
uniform vec2 u_scale;      // 2 / Breite, -2 / Höhe der logischen Fläche
varying vec4 v_colour;
varying vec2 v_uv;
varying float v_fog;
void main() {
    vec2 ndc = (a_pos.xy + 0.5) * u_scale + vec2(-1.0, 1.0);
    gl_Position = vec4(ndc, 2.0 * a_pos.z - 1.0, 1.0) / a_pos.w;
    v_colour = a_colour.zyxw;
    v_uv = a_uv;
    v_fog = a_fog;
}
)";

// Fragment-Shader: Textur mal Vertexfarbe (Stufe 0 MODULATE für Farbe und Alpha), dann Nebel nur auf RGB wie der
// Vertex-Nebel von Direct3D.
const char* const kFragmentShader = R"(#version 120
uniform sampler2D u_tex;
uniform vec3 u_fog_colour;
varying vec4 v_colour;
varying vec2 v_uv;
varying float v_fog;
void main() {
    vec4 c = texture2D(u_tex, v_uv) * v_colour;
    gl_FragColor = vec4(mix(u_fog_colour, c.rgb, v_fog), c.a);
}
)";

GLenum gl_factor(BlendFactor f) {
    switch (f) {
        case BlendFactor::Zero:
            return GL_ZERO;
        case BlendFactor::One:
            return GL_ONE;
        case BlendFactor::SrcColor:
            return GL_SRC_COLOR;
        case BlendFactor::OneMinusSrcColor:
            return GL_ONE_MINUS_SRC_COLOR;
        case BlendFactor::SrcAlpha:
            return GL_SRC_ALPHA;
        case BlendFactor::OneMinusSrcAlpha:
            return GL_ONE_MINUS_SRC_ALPHA;
        case BlendFactor::DstAlpha:
            return GL_DST_ALPHA;
        case BlendFactor::OneMinusDstAlpha:
            return GL_ONE_MINUS_DST_ALPHA;
        case BlendFactor::DstColor:
            return GL_DST_COLOR;
        case BlendFactor::OneMinusDstColor:
            return GL_ONE_MINUS_DST_COLOR;
    }
    return GL_ONE;
}

float channel(uint8_t c) {
    return static_cast<float>(c) / 255.0f;
}

}  // namespace

Status GlBackend::init(const GlApi& gl) {
    shutdown();
    gl_ = &gl;

    auto vs = compile_shader(gl, GL_VERTEX_SHADER, kVertexShader, "screen.vert");
    if (!vs) return Error{vs.error()};
    auto fs = compile_shader(gl, GL_FRAGMENT_SHADER, kFragmentShader, "screen.frag");
    if (!fs) {
        gl.DeleteShader(*vs);
        return Error{fs.error()};
    }
    const GlAttribBinding attribs[] = {
        {"a_pos", kAttrPos}, {"a_colour", kAttrColour}, {"a_fog", kAttrFog}, {"a_uv", kAttrUv}, {nullptr, 0}};
    auto prog = link_program(gl, *vs, *fs, attribs, "screen");
    if (!prog) {
        gl.DeleteShader(*vs);
        gl.DeleteShader(*fs);
        return Error{prog.error()};
    }
    vs_ = *vs;
    fs_ = *fs;
    program_ = *prog;
    u_scale_ = gl.GetUniformLocation(program_, "u_scale");
    u_tex_ = gl.GetUniformLocation(program_, "u_tex");
    u_fog_ = gl.GetUniformLocation(program_, "u_fog_colour");
    gl.UseProgram(program_);
    gl.Uniform1i(u_tex_, 0);

    // 1x1-Weißtextur für Polygone ohne Textur (renderer.md 4.2).
    const uint8_t white[4] = {255, 255, 255, 255};
    glGenTextures(1, &white_);
    glBindTexture(GL_TEXTURE_2D, white_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);

    gl.GenBuffers(1, &vbo_);
    gl.GenBuffers(1, &ibo_);
    state_valid_ = false;
    fog_valid_ = false;
    tex_params_valid_ = false;
    texture_ = 0;
    if (!check_gl_errors("GlBackend::init")) {
        shutdown();
        return Error{"OpenGL-Fehler beim Anlegen des Backends"};
    }
    log::info("GL-Backend bereit (Shaderpaar GLSL 1.20, Weißtextur, Streaming-VBO)");
    return Ok{};
}

void GlBackend::shutdown() {
    if (!gl_) return;
    const GlApi& gl = *gl_;
    if (program_) {
        gl.UseProgram(0);
        gl.DetachShader(program_, vs_);
        gl.DetachShader(program_, fs_);
        gl.DeleteProgram(program_);
    }
    if (vs_) gl.DeleteShader(vs_);
    if (fs_) gl.DeleteShader(fs_);
    if (vbo_) gl.DeleteBuffers(1, &vbo_);
    if (ibo_) gl.DeleteBuffers(1, &ibo_);
    if (white_) glDeleteTextures(1, &white_);
    program_ = vs_ = fs_ = vbo_ = ibo_ = white_ = 0;
    gl_ = nullptr;
}

void GlBackend::begin_frame(int window_w, int window_h, int logical_w, int logical_h) {
    Display d;
    d.set_logical_size(logical_w, logical_h);
    d.set_window_size(window_w, window_h);
    begin_frame(d);
}

void GlBackend::begin_frame(const Display& display) {
    if (!gl_) return;
    const int window_w = display.window_width(), window_h = display.window_height();
    window_w_ = window_w;
    window_h_ = window_h;
    // Bildrechteck der Anzeige; GL zählt y von unten.
    const DisplayRect r = display.viewport();
    viewport_ = {r.x, window_h - (r.y + r.height), r.width, r.height};

    // Ränder: ganzes Fenster schwarz, Tiefe 1.0.
    glDisable(GL_SCISSOR_TEST);
    glViewport(0, 0, window_w, window_h);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClearDepth(1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    logical_w_ = display.logical_width();
    logical_h_ = display.logical_height();
    apply_base_state();
}

void GlBackend::begin_window_space() {
    if (!gl_ || window_w_ <= 0 || window_h_ <= 0) return;
    glViewport(0, 0, window_w_, window_h_);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_DEPTH_TEST);
    gl_->UseProgram(program_);
    gl_->Uniform2f(u_scale_, 2.0f / static_cast<float>(window_w_), -2.0f / static_cast<float>(window_h_));
}

void GlBackend::invalidate_state() {
    if (!gl_ || window_w_ <= 0 || window_h_ <= 0) return;
    // Was ein fremder GL-Teil verändert haben kann: Puffer, Zeichenmodus, Farbmaske, Vorspannung.
    gl_->BindBuffer(GL_ARRAY_BUFFER, 0);
    gl_->BindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glDisable(GL_POLYGON_OFFSET_LINE);
    texture_ = 0;
    texture_mips_ = false;
    apply_base_state();
}

std::vector<uint8_t> GlBackend::read_window_rgba() const {
    std::vector<uint8_t> out;
    if (!gl_ || window_w_ <= 0 || window_h_ <= 0) return out;
    const size_t row = static_cast<size_t>(window_w_) * 4;
    std::vector<uint8_t> up(row * static_cast<size_t>(window_h_));
    glReadPixels(0, 0, window_w_, window_h_, GL_RGBA, GL_UNSIGNED_BYTE, up.data());
    // GL liefert die unterste Zeile zuerst.
    out.resize(up.size());
    for (int y = 0; y < window_h_; ++y) {
        const size_t src = static_cast<size_t>(window_h_ - 1 - y) * row;
        std::copy(up.begin() + static_cast<std::ptrdiff_t>(src), up.begin() + static_cast<std::ptrdiff_t>(src + row),
                  out.begin() + static_cast<std::ptrdiff_t>(static_cast<size_t>(y) * row));
    }
    return out;
}

void GlBackend::apply_base_state() {
    const GlApi& gl = *gl_;
    const int logical_w = logical_w_, logical_h = logical_h_;

    // Bildrechteck der Anzeige.
    glViewport(viewport_.x, viewport_.y, viewport_.width, viewport_.height);
    glScissor(viewport_.x, viewport_.y, viewport_.width, viewport_.height);
    glEnable(GL_SCISSOR_TEST);

    // Grundzustand (set_default_render_states_100058d0): Mischen an, Tiefentest LEQUAL, kein Alphatest. DITHERENABLE
    // setzt das Original nicht; die Direct3D-7-Vorgabe ist aus (laut SDK-Doku, vermutet), in GL ist es an.
    glEnable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDepthRange(0.0, 1.0);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_DITHER);
    glDisable(GL_LIGHTING);
    glFrontFace(GL_CCW);
    glCullFace(GL_BACK);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    gl.UseProgram(program_);
    gl.Uniform2f(u_scale_, 2.0f / static_cast<float>(logical_w > 0 ? logical_w : 1),
                 -2.0f / static_cast<float>(logical_h > 0 ? logical_h : 1));
    state_valid_ = false;
    fog_valid_ = false;
    tex_params_valid_ = false;
    glBindTexture(GL_TEXTURE_2D, texture_ ? texture_ : white_);
}

void GlBackend::clear(bool colour, bool depth, Argb colour_value) {
    if (!gl_) return;
    GLbitfield bits = 0;
    if (colour) {
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glClearColor(channel(argb_r(colour_value)), channel(argb_g(colour_value)), channel(argb_b(colour_value)),
                     channel(argb_a(colour_value)));
        bits |= GL_COLOR_BUFFER_BIT;
    }
    if (depth) {
        glDepthMask(GL_TRUE);
        glClearDepth(1.0);
        bits |= GL_DEPTH_BUFFER_BIT;
    }
    if (bits) glClear(bits);
    state_valid_ = false;  // glDepthMask wurde ggf. verändert
}

void GlBackend::set_fog_colour(Argb fog) {
    if (fog != fog_) {
        fog_ = fog;
        fog_valid_ = false;
    }
}

void GlBackend::set_wireframe(bool on) {
    if (!gl_) return;
    glPolygonMode(GL_FRONT_AND_BACK, on ? GL_LINE : GL_FILL);
}

void GlBackend::set_state(const BlendState& state, bool cull_cw) {
    if (!gl_) return;
    if (!state_valid_ || !(state == state_) || cull_cw != cull_) {
        glBlendFunc(gl_factor(state.src), gl_factor(state.dst));
        glDepthMask(state.depth_write ? GL_TRUE : GL_FALSE);
        if (state.zbias) {
            // ZBIAS zieht näher zum Betrachter; negative Einheiten tun das in GL (Annahme kZBiasUnits).
            glEnable(GL_POLYGON_OFFSET_FILL);
            glEnable(GL_POLYGON_OFFSET_LINE);
            glPolygonOffset(0.0f, -static_cast<float>(state.zbias) * kZBiasUnits);
        } else {
            glDisable(GL_POLYGON_OFFSET_FILL);
            glDisable(GL_POLYGON_OFFSET_LINE);
        }
        if (cull_cw)
            glEnable(GL_CULL_FACE);
        else
            glDisable(GL_CULL_FACE);
        const bool params_change = !state_valid_ || state.wrap != state_.wrap || state.filter != state_.filter ||
                                   state.mipmaps != state_.mipmaps;
        state_ = state;
        cull_ = cull_cw;
        state_valid_ = true;
        if (params_change) tex_params_valid_ = false;
    }
    const Argb fog = effective_fog_colour(state_, fog_);
    if (!fog_valid_ || fog != fog_sent_) {
        gl_->Uniform3f(u_fog_, channel(argb_r(fog)), channel(argb_g(fog)), channel(argb_b(fog)));
        fog_sent_ = fog;
        fog_valid_ = true;
    }
    apply_texture_params();
}

void GlBackend::bind_texture(unsigned texture, bool has_mipmaps) {
    if (!gl_) return;
    if (texture != texture_ || has_mipmaps != texture_mips_) {
        texture_ = texture;
        texture_mips_ = texture ? has_mipmaps : false;
        glBindTexture(GL_TEXTURE_2D, texture_ ? texture_ : white_);
        tex_params_valid_ = false;
    }
    apply_texture_params();
}

void GlBackend::invalidate_texture() {
    if (!gl_) return;
    texture_ = 0;
    texture_mips_ = false;
    glBindTexture(GL_TEXTURE_2D, white_);
    tex_params_valid_ = false;
}

// Adressierung und Filter sind in GL Teil des Texturobjekts, in Direct3D Zustand der Stufe: darum nach jedem
// Textur- oder Zustandswechsel neu setzen.
void GlBackend::apply_texture_params() {
    if (tex_params_valid_ || !state_valid_) return;
    const GLint wrap = state_.wrap == TextureWrap::Repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE;
    const bool linear = state_.filter == TextureFilter::Linear;
    const bool mips = state_.mipmaps && texture_mips_;
    GLint min = linear ? GL_LINEAR : GL_NEAREST;
    if (mips) min = linear ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_LINEAR;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, min);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, linear ? GL_LINEAR : GL_NEAREST);
    tex_params_valid_ = true;
}

void GlBackend::draw_triangles(std::span<const ScreenVertex> vertices, std::span<const uint16_t> indices) {
    draw_indexed(GL_TRIANGLES, 3, vertices, indices);
}

void GlBackend::draw_lines(std::span<const ScreenVertex> vertices, std::span<const uint16_t> indices) {
    draw_indexed(GL_LINES, 2, vertices, indices);
}

void GlBackend::draw_indexed(unsigned mode, size_t per_primitive, std::span<const ScreenVertex> vertices,
                             std::span<const uint16_t> indices) {
    if (!gl_ || vertices.empty() || indices.size() < per_primitive) return;
    // ABWEICHUNG: Das Original prüft Indizes nicht (node_draw_batches_10009b00); hier wird ein falscher Stapel
    // verworfen statt fremden Speicher zu lesen.
    for (const uint16_t i : indices) {
        if (i >= vertices.size()) {
            if (!index_error_logged_) {
                log::error("GlBackend: Index %u bei %zu Ecken, Stapel verworfen", unsigned(i), vertices.size());
                index_error_logged_ = true;
            }
            return;
        }
    }
    if (!state_valid_) set_state(blend_state(BlendMode::Opaque1, false), false);
    const GlApi& gl = *gl_;
    const size_t count = indices.size() - indices.size() % per_primitive;

    // Streaming: Inhalt je Aufruf neu, glBufferData mit GL_STREAM_DRAW gibt dem Treiber jedes Mal frischen Speicher.
    gl.BindBuffer(GL_ARRAY_BUFFER, vbo_);
    gl.BufferData(GL_ARRAY_BUFFER, static_cast<std::ptrdiff_t>(vertices.size_bytes()), vertices.data(), GL_STREAM_DRAW);
    gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo_);
    gl.BufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<std::ptrdiff_t>(count * sizeof(uint16_t)), indices.data(),
                  GL_STREAM_DRAW);

    // Ohne Vertex-Array-Objekte (erst 3.0) gelten die Zeiger global; darum je Aufruf setzen.
    constexpr GLsizei stride = sizeof(ScreenVertex);
    const auto at = [](size_t off) { return reinterpret_cast<const void*>(off); };
    gl.EnableVertexAttribArray(kAttrPos);
    gl.EnableVertexAttribArray(kAttrColour);
    gl.EnableVertexAttribArray(kAttrFog);
    gl.EnableVertexAttribArray(kAttrUv);
    gl.VertexAttribPointer(kAttrPos, 4, GL_FLOAT, GL_FALSE, stride, at(offsetof(ScreenVertex, x)));
    gl.VertexAttribPointer(kAttrColour, 4, GL_UNSIGNED_BYTE, GL_TRUE, stride, at(offsetof(ScreenVertex, colour)));
    gl.VertexAttribPointer(kAttrFog, 1, GL_UNSIGNED_BYTE, GL_TRUE, stride, at(offsetof(ScreenVertex, fog)));
    gl.VertexAttribPointer(kAttrUv, 2, GL_FLOAT, GL_FALSE, stride, at(offsetof(ScreenVertex, u)));

    glDrawElements(static_cast<GLenum>(mode), static_cast<GLsizei>(count), GL_UNSIGNED_SHORT, nullptr);

    gl.DisableVertexAttribArray(kAttrPos);
    gl.DisableVertexAttribArray(kAttrColour);
    gl.DisableVertexAttribArray(kAttrFog);
    gl.DisableVertexAttribArray(kAttrUv);
    gl.BindBuffer(GL_ARRAY_BUFFER, 0);
    gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

Argb GlBackend::read_pixel(int window_x, int window_y) const {
    if (!gl_ || window_x < 0 || window_y < 0 || window_x >= window_w_ || window_y >= window_h_) return 0;
    uint8_t px[4] = {0, 0, 0, 0};
    glReadPixels(window_x, window_h_ - 1 - window_y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
    return argb(px[3], px[0], px[1], px[2]);
}

}  // namespace restta::render

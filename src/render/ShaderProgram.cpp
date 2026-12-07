#include "render/ShaderProgram.hpp"
#include <array>
namespace starta {
namespace {
class Shader {
    GlFunctions &gl;

  public:
    GLuint id;
    Shader(GlFunctions &g, GLenum kind, const char *source) : gl(g), id(g.CreateShader(kind)) {
        gl.ShaderSource(id, 1, &source, nullptr);
        gl.CompileShader(id);
        GLint ok;
        gl.GetShaderiv(id, 0x8b81, &ok);
        if (!ok) {
            std::array<char, 4096> log{};
            gl.GetShaderInfoLog(id, log.size(), nullptr, log.data());
            gl.DeleteShader(id);
            throw std::runtime_error(log.data());
        }
    }
    ~Shader() {
        gl.DeleteShader(id);
    }
};
} // namespace
ShaderProgram::ShaderProgram(GlFunctions &g, const char *vs, const char *fs) : gl(g) {
    Shader vertex(gl, 0x8b31, vs), fragment(gl, 0x8b30, fs);
    program = gl.CreateProgram();
    gl.AttachShader(program, vertex.id);
    gl.AttachShader(program, fragment.id);
    gl.LinkProgram(program);
    GLint ok;
    gl.GetProgramiv(program, 0x8b82, &ok);
    if (!ok) {
        std::array<char, 4096> log{};
        gl.GetProgramInfoLog(program, log.size(), nullptr, log.data());
        gl.DeleteProgram(program);
        throw std::runtime_error(log.data());
    }
}
ShaderProgram::~ShaderProgram() {
    gl.DeleteProgram(program);
}
void ShaderProgram::uniform(const char *key, Vec3 v) const {
    gl.Uniform3f(gl.GetUniformLocation(program, key), float(v.x), float(v.y), float(v.z));
}
void ShaderProgram::uniform(const char *key, float v) const {
    gl.Uniform1f(gl.GetUniformLocation(program, key), v);
}
} // namespace starta

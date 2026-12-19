#include<Graphic/Frontend/Shader/Shader.h>
#include<eastl/vector.h>
#include<exception>
#include<stdexcept>
#include<string>

#if defined(PITAYA_GRAPHICS_OPENGL)
#include<GL/glew.h>

namespace
{
    struct ShaderSourceInfo
    {
        GLenum type;
        const char* source = nullptr;
        GLint length = 0;
    };
    void CleanupOpenGLShaders(const eastl::vector<GLuint>& shaderIds)
    {
        for (auto id : shaderIds)
        {
            glDeleteShader(id);
        }
    }
    GLuint CreateOpenGLShaders(const eastl::vector<ShaderSourceInfo>& shaders)
    {
        if (shaders.empty()) { throw std::runtime_error("No shaders provided!"); }

        GLuint programId = glCreateProgram();
        eastl::vector<GLuint> compiledShaders;
        for (const auto& info : shaders)
        {
            if (!info.source)
            {
                CleanupOpenGLShaders(compiledShaders);
                glDeleteProgram(programId);
                throw std::runtime_error("Shader source is empty!");
            }

            GLuint shaderId = glCreateShader(info.type);
            glShaderSource(shaderId, 1, &info.source, &info.length);
            glCompileShader(shaderId);

            int success = 0;
            glGetShaderiv(shaderId, GL_COMPILE_STATUS, &success);
            if (!success)
            {
                char buffer[1024] = {};
                glGetShaderInfoLog(shaderId, sizeof(buffer), NULL, buffer);

                std::string typeStr;
                if (info.type == GL_VERTEX_SHADER) { typeStr = "Vertex"; }
                else if (info.type == GL_FRAGMENT_SHADER) { typeStr = "Fragment"; }
                else if (info.type == GL_GEOMETRY_SHADER) { typeStr = "Geometry"; }

                glDeleteShader(shaderId);
                CleanupOpenGLShaders(compiledShaders);
                glDeleteProgram(programId);
                throw std::runtime_error(typeStr + " Compile Fail: " + buffer);
            }

            glAttachShader(programId, shaderId);
            compiledShaders.push_back(shaderId);
        }

        glLinkProgram(programId);
        int success = 0;
        glGetProgramiv(programId, GL_LINK_STATUS, &success);
        if (!success)
        {
            char buffer[1024] = {};
            glGetProgramInfoLog(programId, sizeof(buffer), NULL, buffer);

            CleanupOpenGLShaders(compiledShaders);
            glDeleteProgram(programId);
            throw std::runtime_error("Shader Link Fail: " + std::string(buffer));
        }

        for (auto id : compiledShaders)
        {
            glDetachShader(programId, id);
            glDeleteShader(id);
        }

        return programId;
    }
}

Pitaya::Graphic::Shader Pitaya::Graphic::Shader::Factory::Create(const char* vertexSource, size_t vertexSize, const char* fragmentSource, size_t fragmentSize)
{
    return { CreateOpenGLShaders({{ GL_VERTEX_SHADER, vertexSource, static_cast<GLint>(vertexSize) },
                { GL_FRAGMENT_SHADER, fragmentSource, static_cast<GLint>(fragmentSize) } }) };
}
Pitaya::Graphic::Shader Pitaya::Graphic::Shader::Factory::Create(const char* vertexSource, size_t vertexSize, const char* fragmentSource, size_t fragmentSize, const char* geometrySource, size_t geometrySize)
{
    return { CreateOpenGLShaders({ { GL_VERTEX_SHADER, vertexSource, static_cast<GLint>(vertexSize) },
                { GL_FRAGMENT_SHADER, fragmentSource, static_cast<GLint>(fragmentSize) },
                { GL_GEOMETRY_SHADER, geometrySource, static_cast<GLint>(geometrySize) } }) };
}
void Pitaya::Graphic::Shader::Factory::Destroy(Pitaya::Graphic::Shader shader)
{
    GLuint programId = shader.Id;
    if (programId){ glDeleteProgram(programId); }
}
#endif

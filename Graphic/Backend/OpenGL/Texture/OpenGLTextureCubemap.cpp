#include<Graphic/Frontend/Texture/TextureCubemap.h>
#include<Graphic/Backend/OpenGL/PixelFormatGL.h>
#include<vector>

#if defined(PITAYA_GRAPHICS_OPENGL)
#include<GL/glew.h>

Pitaya::Graphic::TextureCubemap Pitaya::Graphic::TextureCubemap::Factory::Create(const void** datas, const int* widths, const int* heights, PixelFormat format, bool isGenerateMipmap, bool isNearest)
{
    const auto triplet = Pitaya::Graphic::PixelFormatToGL(format);

    GLuint target = 0;
    glGenTextures(1, &target);
    glBindTexture(GL_TEXTURE_CUBE_MAP, target);

    for (int i = 0; i < 6; i++)
    {
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, triplet.InternalFormat, widths[i], heights[i], 0, triplet.Format, triplet.Type, datas[i]);
    }

    if (isGenerateMipmap)
    {
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glGenerateMipmap(GL_TEXTURE_CUBE_MAP);
    }
    else
    {
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, isNearest ? GL_NEAREST : GL_LINEAR);
    }

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, isNearest ? GL_NEAREST : GL_LINEAR);

    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

    GLuint64 handle = glGetTextureHandleARB(target);
    glMakeTextureHandleResidentARB(handle);
    return { target, handle };
}
Pitaya::Graphic::TextureCubemap Pitaya::Graphic::TextureCubemap::Factory::Create(int size, int mipLevels, PixelFormat format)
{
    const auto triplet = Pitaya::Graphic::PixelFormatToGL(format);

    GLuint target = 0;
    glGenTextures(1, &target);
    glBindTexture(GL_TEXTURE_CUBE_MAP, target);

    // Allocate immutable storage for all six faces and their mip levels.
    glTexStorage2D(GL_TEXTURE_CUBE_MAP, mipLevels, triplet.InternalFormat, size, size);

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, mipLevels > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

    GLuint64 handle = glGetTextureHandleARB(target);
    glMakeTextureHandleResidentARB(handle);
    return { target, handle };
}
void  Pitaya::Graphic::TextureCubemap::Factory::Destroy(Pitaya::Graphic::TextureCubemap textureCubemap)
{
    GLuint64 handle = textureCubemap.SamplerId;
    if (handle) { glMakeTextureHandleNonResidentARB(handle); }
    GLuint target = textureCubemap.Id;
    if (target > 0) { glDeleteTextures(1, &target); }
}
#endif

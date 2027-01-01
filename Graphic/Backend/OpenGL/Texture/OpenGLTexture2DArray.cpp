#include<Graphic/Frontend/Texture/Texture2DArray.h>
#include<Graphic/Backend/OpenGL/PixelFormatGL.h>

#if defined(PITAYA_GRAPHICS_OPENGL)
#include<GL/glew.h>

Pitaya::Graphic::Texture2DArray Pitaya::Graphic::Texture2DArray::Factory::Create(int width, int height, int layers, PixelFormat format)
{
    const auto triplet = Pitaya::Graphic::PixelFormatToGL(format);
    const bool isDepth = Pitaya::Graphic::PixelFormatIsDepth(format);

    GLuint target = 0;
    glGenTextures(1, &target);
    glBindTexture(GL_TEXTURE_2D_ARRAY, target);

    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, triplet.InternalFormat, width, height, layers, 0, triplet.Format, triplet.Type, nullptr);

    if (isDepth)
    {
        // Use linear filtering, a border, and hardware depth comparison for shadow maps.
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        // A border depth of 1.0 keeps samples outside the shadow map lit.
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
        float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        glTexParameterfv(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_BORDER_COLOR, borderColor);

        // Enable depth comparison for sampler2DArrayShadow.
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
    }
    else
    {
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_REPEAT);
    }

    glBindTexture(GL_TEXTURE_2D_ARRAY, 0);

    GLuint64 handle = glGetTextureHandleARB(target);
    glMakeTextureHandleResidentARB(handle);
    return { target, handle };
}
void Pitaya::Graphic::Texture2DArray::Factory::Destroy(Pitaya::Graphic::Texture2DArray texture2DArray)
{
    GLuint64 handle = texture2DArray.SamplerId;
    if (handle) { glMakeTextureHandleNonResidentARB(handle); }
    GLuint target = texture2DArray.Id;
    if (target != 0) { glDeleteTextures(1, &target); }
}
#endif

#include<Graphic/Frontend/Texture/Texture2D.h>
#include<Graphic/Backend/OpenGL/PixelFormatGL.h>

#if defined(PITAYA_GRAPHICS_OPENGL)
#include<GL/glew.h>

Pitaya::Graphic::Texture2D Pitaya::Graphic::Texture2D::Factory::Create(const void* data, int width, int height, PixelFormat format, bool isGenerateMipmap, bool isNearest, AddressMode addressMode)
{
	const auto triplet = Pitaya::Graphic::PixelFormatToGL(format);

	GLuint target = 0;
	glGenTextures(1, &target);
	glBindTexture(GL_TEXTURE_2D, target);

	const GLint wrap = addressMode == AddressMode::ClampToEdge ? GL_CLAMP_TO_EDGE : GL_REPEAT;
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, isNearest ? GL_NEAREST : GL_LINEAR);

	glTexImage2D(GL_TEXTURE_2D, 0, triplet.InternalFormat, width, height, 0, triplet.Format, triplet.Type, data);

	if (isGenerateMipmap)
	{
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, isNearest ? GL_NEAREST_MIPMAP_NEAREST : GL_LINEAR_MIPMAP_LINEAR);
		glGenerateMipmap(GL_TEXTURE_2D);
	}
	else
	{
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, isNearest ? GL_NEAREST : GL_LINEAR);
	}

	glBindTexture(GL_TEXTURE_2D, 0);

	GLuint64 handle = glGetTextureHandleARB(target);
	glMakeTextureHandleResidentARB(handle);
	return { target, handle };
}
void Pitaya::Graphic::Texture2D::Factory::Destroy(Pitaya::Graphic::Texture2D texture)
{
	GLuint64 handle = texture.SamplerId;
	if (handle) { glMakeTextureHandleNonResidentARB(handle); }
	GLuint id = texture.Id;
	if (id > 0) { glDeleteTextures(1, &id); }
}
#endif

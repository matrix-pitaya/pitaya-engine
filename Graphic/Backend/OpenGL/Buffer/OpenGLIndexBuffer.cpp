#include<Graphic/Frontend/Buffer/IndexBuffer.h>

#if defined(PITAYA_GRAPHICS_OPENGL)
#include<GL/glew.h>

Pitaya::Graphic::IndexBuffer Pitaya::Graphic::IndexBuffer::Factory::Create(const uint32_t* indices, uint32_t count)
{
	GLuint EBO = 0;
	glGenBuffers(1, &EBO);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);		// Bind the VAO first so it records this element buffer binding.
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, count * sizeof(uint32_t), indices, GL_STATIC_DRAW);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	return { EBO ,count };
}
void Pitaya::Graphic::IndexBuffer::Factory::Destroy(Pitaya::Graphic::IndexBuffer indexBuffer)
{
	GLuint EBO = indexBuffer.Id;
	if (EBO > 0){ glDeleteBuffers(1, &EBO); }
}
#endif
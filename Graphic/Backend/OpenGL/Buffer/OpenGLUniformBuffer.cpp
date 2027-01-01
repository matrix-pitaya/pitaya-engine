#include<Graphic/Frontend/Buffer/UniformBuffer.h>

#if defined(PITAYA_GRAPHICS_OPENGL)
#include<GL/glew.h>

Pitaya::Graphic::UniformBuffer Pitaya::Graphic::UniformBuffer::Factory::Create(uint32_t size, uint32_t bindingPoint)
{
	GLuint UBO = 0;
	glGenBuffers(1, &UBO);
	glBindBuffer(GL_UNIFORM_BUFFER, UBO);
	glBufferData(GL_UNIFORM_BUFFER, size, NULL, GL_DYNAMIC_DRAW); // The uniform data changes frequently.
	glBindBufferBase(GL_UNIFORM_BUFFER, bindingPoint, UBO);
	glBindBuffer(GL_UNIFORM_BUFFER, 0);
	return { UBO, size, bindingPoint };
}
void Pitaya::Graphic::UniformBuffer::Factory::Destroy(Pitaya::Graphic::UniformBuffer uniformBuffer)
{
	GLuint UBO = uniformBuffer.Id;
	if (UBO > 0) { glDeleteBuffers(1, &UBO); }
}
#endif
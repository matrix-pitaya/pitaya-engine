#pragma once

#include<Core/RefCount/RefCount.h>
#include<Graphic/Common/Identifier.h>
#include<Graphic/Layout/BufferLayout.h>

namespace Pitaya::Graphic
{
	class RHIDevice;
	struct VertexBuffer
	{
		struct Factory
		{
			friend class RHIDevice;
		private:
			static VertexBuffer Create(const float* vertices, uint32_t size, BufferLayout layout);
			static void Destroy(VertexBuffer);
		};

		Pitaya::Graphic::Identifier<VertexBuffer> Id = 0;
		Pitaya::Graphic::BufferLayout layout;
	};
}

#pragma once

#include<Core/RefCount/RefCount.h>
#include<GPU/Common/Identifier.h>

namespace Pitaya::GPU
{
	class RHIDevice;
	struct VertexBuffer
	{
		struct Factory
		{
			friend class RHIDevice;
		private:
			static VertexBuffer Create(const float* vertices, uint32_t size);
			static void Destroy(VertexBuffer);
		};

		Pitaya::GPU::Identifier<VertexBuffer> Id = 0;
	};
}

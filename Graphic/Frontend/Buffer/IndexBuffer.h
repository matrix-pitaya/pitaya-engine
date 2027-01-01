#pragma once

#include<Core/RefCount/RefCount.h>
#include<Graphic/Common/Identifier.h>

#include<cstdint>

namespace Pitaya::Graphic
{
	class GraphicsDevice;
	struct IndexBuffer
	{
		struct Factory
		{
			friend class GraphicsDevice;
		private:
			static IndexBuffer Create(const uint32_t* indices, uint32_t count);
			static void Destroy(IndexBuffer);
		};

		Pitaya::Graphic::Identifier<IndexBuffer> Id = 0;
		uint32_t count = 0;
	};
}

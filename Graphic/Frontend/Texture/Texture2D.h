#pragma once

#include<Graphic/Common/Identifier.h>
#include<Graphic/Common/PixelFormat.h>
#include<cstdint>

namespace Pitaya::Graphic
{
	class GraphicsDevice;
	struct Texture2D
	{
		enum class AddressMode : uint8_t
		{
			Repeat,
			ClampToEdge
		};

		struct Factory
		{
			friend class GraphicsDevice;
		private:
			static Texture2D Create(const void* data, int width, int height, PixelFormat format, bool isGenerateMipmap, bool isNearest, AddressMode addressMode = AddressMode::Repeat);
			static void Destroy(Texture2D);
		};

		Pitaya::Graphic::Identifier<Texture2D> Id = 0;
		Pitaya::Graphic::Identifier<Texture2D> SamplerId = 0;
	};
}

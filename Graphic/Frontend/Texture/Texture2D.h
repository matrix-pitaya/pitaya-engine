#pragma once

#include<Graphic/Common/Identifier.h>
#include<Graphic/Common/PixelFormat.h>

namespace Pitaya::Graphic
{
	class GraphicsDevice;
	struct Texture2D
	{
		struct Factory
		{
			friend class GraphicsDevice;
		private:
			static Texture2D Create(const void* data, int width, int height, PixelFormat format, bool isGenerateMipmap, bool isNearest);
			static void Destroy(Texture2D);
		};

		Pitaya::Graphic::Identifier<Texture2D> Id = 0;
		Pitaya::Graphic::Identifier<Texture2D> SamplerId = 0;
	};
}

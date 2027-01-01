#pragma once

#include<Graphic/Common/Identifier.h>
#include<Graphic/Common/PixelFormat.h>

namespace Pitaya::Graphic
{
	class GraphicsDevice;
	struct TextureCubemap
	{
		struct Factory
		{
			friend class GraphicsDevice;
		private:
			// Import a cubemap from six face images.
			static TextureCubemap Create(const void** datas, const int* widths, const int* heights, PixelFormat format, bool isGenerateMipmap, bool isNearest);
			// Create an empty cubemap with a mip chain for IBL baking.
			static TextureCubemap Create(int size, int mipLevels, PixelFormat format);
			static void Destroy(TextureCubemap);
		};

		Pitaya::Graphic::Identifier<TextureCubemap> Id = 0;
		Pitaya::Graphic::Identifier<TextureCubemap> SamplerId = 0;
	};
}

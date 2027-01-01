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
			// 用 6 面图像数据创建 cubemap（导入路径）
			static TextureCubemap Create(const void** datas, const int* widths, const int* heights, PixelFormat format, bool isGenerateMipmap, bool isNearest);
			// 创建空 cubemap（含 mip 链），用于 IBL 预计算时作为渲染目标
			static TextureCubemap Create(int size, int mipLevels, PixelFormat format);
			static void Destroy(TextureCubemap);
		};

		Pitaya::Graphic::Identifier<TextureCubemap> Id = 0;
		Pitaya::Graphic::Identifier<TextureCubemap> SamplerId = 0;
	};
}

#pragma once

#include<Core/Identifier/GUID.h>
#include<Core/Container/SlotMap.h>
#include<Graphic/Common/Identifier.h>
#include<Graphic/Common/TextureType.h>
#include<Asset/Common/TextureUsage.h>

namespace Pitaya::Asset
{
	struct Texture
	{
		union
		{
			Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2D>::Handle Texture2DHandle = {};
			Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2DArray>::Handle Texture2DArrayHandle;
			Pitaya::Core::SlotMap<Pitaya::Graphic::TextureCubemap>::Handle TextureCubemapHandle;
		};
		Pitaya::Graphic::TextureType Type = Graphic::TextureType::Texture2D;
		TextureUsage Usage = TextureUsage::Color;

		//Texture 1-12
		inline static constexpr const Pitaya::Core::GUID White      = Pitaya::Core::GUID("00000000-0000-0000-0000-000000000001");
		inline static constexpr const Pitaya::Core::GUID Black      = Pitaya::Core::GUID("00000000-0000-0000-0000-000000000002");
		inline static constexpr const Pitaya::Core::GUID FlatNormal = Pitaya::Core::GUID("00000000-0000-0000-0000-000000000003");
	};
}

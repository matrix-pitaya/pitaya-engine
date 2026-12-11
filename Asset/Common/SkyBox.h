#pragma once

#include<Core/Container/SlotMap.h>
#include<Core/Identifier/GUID.h>
#include<Graphic/Frontend/Texture/Texture2D.h>
#include<Graphic/Frontend/Texture/TextureCubemap.h>

namespace Pitaya::Asset
{
	struct SkyBox
	{
		Pitaya::Core::SlotMap<Pitaya::Graphic::Texture2D>::Handle EquirectHandle;
		Pitaya::Core::SlotMap<Pitaya::Graphic::TextureCubemap>::Handle EnvCubemapHandle;
		Pitaya::Core::SlotMap<Pitaya::Graphic::TextureCubemap>::Handle IrradianceHandle;
		Pitaya::Core::SlotMap<Pitaya::Graphic::TextureCubemap>::Handle PrefilteredHandle;

		inline static constexpr const Pitaya::Core::GUID Default =
			Pitaya::Core::GUID("00000000-0000-0001-0001-000000000000");
	};
}

#pragma once

#include<Asset/Common/AssetRef.h>
#include<Asset/Common/Material.h>
#include<eastl/vector.h>

namespace Pitaya::Runtime
{
	struct MaterialOverride
	{
		inline eastl::vector<Pitaya::Asset::AssetRef<Pitaya::Asset::Material>>& GetOverrideMaterials() noexcept
		{
			return overrideMaterials;
		}

	private:
		eastl::vector<Pitaya::Asset::AssetRef<Pitaya::Asset::Material>> overrideMaterials;
	};
}
#pragma once

#include<Core/Asset/AssetRef.h>
#include<Asset/Common/Material.h>
#include<eastl/vector.h>

namespace Pitaya::Runtime
{
	struct MaterialOverride
	{
		inline eastl::vector<Pitaya::Core::AssetRef<Pitaya::Asset::Material>>& GetOverrideMaterials() noexcept
		{
			return overrideMaterials;
		}

	private:
		eastl::vector<Pitaya::Core::AssetRef<Pitaya::Asset::Material>> overrideMaterials;
	};
}
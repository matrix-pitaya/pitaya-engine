#pragma once

#include<Core/Utils/Type.h>
#include<cstdint>
#include<eastl/string_view.h>

namespace Pitaya::Import
{
	enum class MeshAPI : uint8_t
	{
		Assimp = 0,

		Invalid
	};

	inline constexpr const size_t MeshAPICount = static_cast<size_t>(MeshAPI::Invalid);
	inline constexpr const char* GetMeshAPIName(MeshAPI api) noexcept
	{
		switch (api)
		{
			case MeshAPI::Assimp:	return "Assimp";
			case MeshAPI::Invalid:	return "Invalid";
			default:				return "Invalid";
		}
	}

	template<Pitaya::Core::StringViewType StringView = eastl::string_view>
	inline constexpr StringView ToString(MeshAPI api) noexcept
	{
		return GetMeshAPIName(api);
	}
}

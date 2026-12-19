#pragma once

#include<Core/Utils/Type.h>
#include<eastl/string_view.h>
#include<cstdint>

namespace Pitaya::Physics
{
	enum class CollisionLayer : uint32_t
	{
		Empty   = 0,
		Default = 1 << 0,
		All     = 0xFFFFFFFF,
	};

	inline constexpr const char* GetCollisionLayerName(CollisionLayer collisionLayer) noexcept
	{
		switch (collisionLayer)
		{
			case Pitaya::Physics::CollisionLayer::Empty:		return "Empty";
			case Pitaya::Physics::CollisionLayer::Default:		return "Default";
			case Pitaya::Physics::CollisionLayer::All:			return "All";
			default:											return "unknwon";
		}
	}

	template<Pitaya::Core::StringViewType StringView = eastl::string_view>
	inline constexpr StringView ToString(CollisionLayer collisionLayer) noexcept
	{
		return GetCollisionLayerName(collisionLayer);
	}
}

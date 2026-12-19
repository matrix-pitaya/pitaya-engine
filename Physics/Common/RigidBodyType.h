#pragma once

#include<Core/Utils/Type.h>
#include<eastl/string_view.h>
#include<cstdint>

namespace Pitaya::Physics
{
	enum class RigidBodyType : uint32_t
	{
		Static,
		Dynamic,
		Kinematic
	};


	inline constexpr const char* GetRigidBodyTypeName(RigidBodyType rigidBodyType) noexcept
	{
		switch (rigidBodyType)
		{
			case RigidBodyType::Static:			return "Static";
			case RigidBodyType::Dynamic:		return "Dynamic";
			case RigidBodyType::Kinematic:		return "Kinematic";
			default:							return "unknwon";
		}
	}

	template<Pitaya::Core::StringViewType StringView = eastl::string_view>
	inline constexpr StringView ToString(RigidBodyType rigidBodyType) noexcept
	{
		return GetRigidBodyTypeName(rigidBodyType);
	}
}

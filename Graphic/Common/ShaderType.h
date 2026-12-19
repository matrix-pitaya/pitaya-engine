#pragma once

#include<Core/Utils/String.h>
#include<Core/Utils/StateFlags.h>
#include<eastl/string_view.h>
#include<eastl/string.h>
#include<cstdint>

namespace Pitaya::Graphic
{
	enum class ShaderType : uint32_t
	{
		Empty = 0,

		Vertex = 1 << 0,
		Geometry = 1 << 1,
		Fragment = 1 << 2,
	};

	template<typename T>
	T ToEnum(eastl::string_view) noexcept;

	template<>
	inline Pitaya::Graphic::ShaderType ToEnum<Pitaya::Graphic::ShaderType>(eastl::string_view strview) noexcept
	{
		eastl::string str = Pitaya::Core::ToLower(strview);
		if (str == "vertex") { return Pitaya::Graphic::ShaderType::Vertex; }
		else if (str == "fragment") { return Pitaya::Graphic::ShaderType::Fragment; }
		else if (str == "geometry") { return Pitaya::Graphic::ShaderType::Geometry; }
		else { return Pitaya::Graphic::ShaderType::Empty; }
	}
}

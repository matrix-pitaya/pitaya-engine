#pragma once

#include<Core/Utils/String.h>
#include<eastl/string_view.h>
#include<eastl/string.h>
#include<cstdint>

namespace Pitaya::Graphic
{
	enum class TextureCubemapFace : uint8_t
	{
		Px = 0,
		Py,
		Pz,
		Nx,
		Ny,
		Nz,

		Unknown
	};

	template<typename T>
	T ToEnum(eastl::string_view) noexcept;

	template<>
	inline Pitaya::Graphic::TextureCubemapFace ToEnum<Pitaya::Graphic::TextureCubemapFace>(eastl::string_view strview) noexcept
	{
		eastl::string str = Pitaya::Core::ToLower(strview);
		if (str == "right") { return Pitaya::Graphic::TextureCubemapFace::Px; }
		else if (str == "left") { return Pitaya::Graphic::TextureCubemapFace::Py; }
		else if (str == "top") { return Pitaya::Graphic::TextureCubemapFace::Pz; }
		else if (str == "bottom") { return Pitaya::Graphic::TextureCubemapFace::Nx; }
		else if (str == "front") { return Pitaya::Graphic::TextureCubemapFace::Ny; }
		else if (str == "back") { return Pitaya::Graphic::TextureCubemapFace::Nz; }
		else { return Pitaya::Graphic::TextureCubemapFace::Unknown; }
	}
}

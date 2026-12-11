#pragma once

#include<cstdint>
#include<Core/Utils/String.h>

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
	T ToEnum(std::string_view) noexcept;

	template<>
	inline Pitaya::Graphic::TextureCubemapFace ToEnum<Pitaya::Graphic::TextureCubemapFace>(std::string_view strview) noexcept
	{
		std::string str = Pitaya::Core::ToLower(strview);
		if (str == "right") { return Pitaya::Graphic::TextureCubemapFace::Px; }
		else if (str == "left") { return Pitaya::Graphic::TextureCubemapFace::Py; }
		else if (str == "top") { return Pitaya::Graphic::TextureCubemapFace::Pz; }
		else if (str == "bottom") { return Pitaya::Graphic::TextureCubemapFace::Nx; }
		else if (str == "front") { return Pitaya::Graphic::TextureCubemapFace::Ny; }
		else if (str == "back") { return Pitaya::Graphic::TextureCubemapFace::Nz; }
		else { return Pitaya::Graphic::TextureCubemapFace::Unknown; }
	}
}

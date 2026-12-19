#pragma once

#include<Core/Utils/Type.h>
#include<eastl/string_view.h>
#include<cstdint>

namespace Pitaya::Render
{
	enum class PostProcessType : uint32_t
	{
		Bilt = 0,
		GammaCorrection,
		Bloom,
		ToneMapping,

		Invalid
	};
	inline constexpr const char* GetPostProcessTypeName(PostProcessType postProcessType) noexcept
	{
		switch (postProcessType)
		{
			case PostProcessType::Bilt:					return "Bilt";
			case PostProcessType::GammaCorrection:		return "GammaCorrection";
			case PostProcessType::Bloom:				return "Bloom";
			case PostProcessType::ToneMapping:			return "ToneMapping";
			case PostProcessType::Invalid:				return "Invalid";
			default:									return "unknwon";
		}
	}
	template<Pitaya::Core::StringViewType StringView = eastl::string_view>
	inline constexpr StringView ToString(PostProcessType postProcessType) noexcept
	{
		return GetPostProcessTypeName(postProcessType);
	}
}

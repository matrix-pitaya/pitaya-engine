#pragma once

#include<Core/Utils/Type.h>
#include<eastl/string_view.h>
#include<cstdint>

namespace Pitaya::Render
{
	enum class RenderLayer : uint32_t
	{
		Empty         = 0,

		Default       = 1 << 0,
		Transparent   = 1 << 1,
		UI            = 1 << 2,

		EditorOnly    = 1u << 31,
		All           = 0xFFFFFFFF
	};

	inline constexpr const char* GetRenderLayerName(RenderLayer renderLayer) noexcept
	{
		switch (renderLayer)
		{
			case RenderLayer::Empty:			return "Empty";
			case RenderLayer::Default:			return "Default";
			case RenderLayer::Transparent:		return "Transparent";
			case RenderLayer::UI:				return "UI";
			case RenderLayer::EditorOnly:	    return "EditorOnly";
			case RenderLayer::All:				return "All";
			default:							return "unknwon";
		}
	}
	template<Pitaya::Core::StringViewType StringView = eastl::string_view>
	inline constexpr StringView ToString(RenderLayer renderLayer) noexcept
	{
		return GetRenderLayerName(renderLayer);
	}
}

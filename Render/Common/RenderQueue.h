#pragma once

#include<Core/Utils/Type.h>
#include<cstdint>

namespace Pitaya::Render
{
	enum class RenderQueue : uint32_t
	{
		Background = 1000,
		Geometry = 2000,
		AlphaTest = 2450,
		Transparent = 3000,
		Overlay = 4000
	};

	inline constexpr const char* GetRenderQueueName(Pitaya::Render::RenderQueue renderQueue) noexcept
	{
		switch (renderQueue)
		{
			case Pitaya::Render::RenderQueue::Background:   return "Background";
			case Pitaya::Render::RenderQueue::Geometry:		return "Geometry";
			case Pitaya::Render::RenderQueue::AlphaTest:	return "AlphaTest";
			case Pitaya::Render::RenderQueue::Transparent:	return "Transparent";
			case Pitaya::Render::RenderQueue::Overlay:	    return "Overlay";
			default:									    return "unknwon";
		}
	}

	template<Pitaya::Core::StringViewType StringView = eastl::string_view>
	inline constexpr StringView ToString(RenderQueue renderQueue) noexcept
	{
		return GetRenderQueueName(renderQueue);
	}
}

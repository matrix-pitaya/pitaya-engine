#pragma once

#include<Core/PassKey/PassKey.h>
#include<eastl/string.h>
#include<eastl/string_view.h>

namespace Pitaya::Runtime
{
	class GameScene;
	struct Metadata
	{
	public:
		Metadata(eastl::string_view value)
		{
			SetName(value);
		}

	public:
		inline eastl::string_view GetName() const noexcept
		{
			return name;
		}

	public:
		inline void SetName(eastl::string_view value)
		{
			// ImGui and Mono consume null-terminated entity names.
			name = value.substr(0, value.find('\0'));
		}
		inline void SetActive(bool active) noexcept
		{
			if (this->active != active)
			{
				this->active = active;
				this->dirty = true;
			}
		}

	public:
		inline bool IsActive() const noexcept
		{
			return active;
		}
		inline bool IsDirty() const noexcept
		{
			return dirty;
		}

	public:
		inline void MarkDirty(Pitaya::Core::PassKey<GameScene>) noexcept
		{
			dirty = true;
		}
		inline void MarkClear(Pitaya::Core::PassKey<GameScene>) noexcept
		{
			dirty = false;
		}

	private:
		eastl::string name;
		bool active = true;	// Local active state before applying the parent's state.
		bool dirty = true;	// Recompute the effective active state on the next hierarchy update.
	};
}

#pragma once

#include<Core/PassKey/PassKey.h>
#include<Core/Utils/String.h>

#include<array>
#include<eastl/string_view.h>

namespace Pitaya::Runtime
{
	class GameScene;
	struct Metadata
	{
	public:
		Metadata(eastl::string_view name)
		{
			Pitaya::Core::CopyStringToBuffer(name, this->name.data(), this->name.size());
		}

	public:
		inline eastl::string_view GetName() const noexcept
		{
			return name.data();
		}

	public:
		inline void SetName(eastl::string_view name) noexcept
		{
			Pitaya::Core::CopyStringToBuffer(name, this->name.data(), this->name.size());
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

	public:
		inline static constexpr const uint32_t MAX_STR_SIZE = 64;

	private:
		std::array<char, MAX_STR_SIZE> name = {};
		bool active = true;	// 处理物体是否激活
		bool dirty = true;	// 活性脏标记
	};
}

#pragma once

#include<Context/Context.h>
#include<cstdint>
#include<stdexcept>
#include<utility>

namespace Pitaya::Runtime { class GameScene; }

namespace Pitaya::Engine
{
	template<>
	struct FuncTable<Pitaya::Runtime::GameWorld>
	{
		friend class Pitaya::Engine::Engine;
	private:
		FuncTable() = default;
		~FuncTable() = default;

	public:
		FuncTable(const FuncTable&) = delete;
		FuncTable& operator=(const FuncTable&) = delete;
		FuncTable(FuncTable&&) = delete;
		FuncTable& operator=(FuncTable&&) = delete;

	public:
		inline bool Verify() const
		{
			if (!OnGetActiveScene) { throw std::runtime_error("Delegates miss [GameWorld::GetActiveScene] Function!"); }
			if (!OnGetActiveSceneAndVersion) { throw std::runtime_error("Delegates miss [GameWorld::GetActiveSceneAndVersion] Function!"); }
			return true;
		}
		inline void Nullify() noexcept
		{
			OnGetActiveScene = nullptr;
			OnGetActiveSceneAndVersion = nullptr;
		}

	public:
		inline Pitaya::Runtime::GameScene* InvokeOnGetActiveScene() const noexcept
		{
			return OnGetActiveScene();
		}
		inline std::pair<Pitaya::Runtime::GameScene*, uint32_t> InvokeOnGetActiveSceneAndVersion() const noexcept
		{
			return OnGetActiveSceneAndVersion();
		}

	private:
		Pitaya::Runtime::GameScene* (ENGINE_CALL *OnGetActiveScene)() noexcept = nullptr;
		std::pair<Pitaya::Runtime::GameScene*, uint32_t> (ENGINE_CALL *OnGetActiveSceneAndVersion)() noexcept = nullptr;
	};
}

namespace Pitaya::Runtime
{
	inline Pitaya::Runtime::GameScene* GetActiveScene() noexcept
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Runtime::GameWorld>().InvokeOnGetActiveScene();
	}
	inline std::pair<Pitaya::Runtime::GameScene*, uint32_t> GetActiveSceneAndVersion() noexcept
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Runtime::GameWorld>().InvokeOnGetActiveSceneAndVersion();
	}
}

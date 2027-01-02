#pragma once

#include<Context/Context.h>
#include<Runtime/Common/ManagedMemoryStats.h>
#include<cstdint>
#include<filesystem>
#include<stdexcept>
#include<utility>

namespace Pitaya::Runtime
{
	class GameScene;
}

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
			if (!OnGetActiveSceneAndVersion) { throw std::runtime_error("Delegates miss [GameWorld::GetActiveSceneAndVersion] Function!"); }
			if (!OnSaveScene || !OnLoadScene) { throw std::runtime_error("Missing scene file functions."); }
			return true;
		}
		inline void Nullify() noexcept
		{
			OnSaveScene = nullptr;
			OnLoadScene = nullptr;
			OnGetActiveSceneAndVersion = nullptr;
		}

	public:
		inline bool InvokeOnSaveScene(const std::filesystem::path& path) const
		{
			return OnSaveScene(path);
		}
		inline bool InvokeOnLoadScene(const std::filesystem::path& path) const
		{
			return OnLoadScene(path);
		}
		inline std::pair<Pitaya::Runtime::GameScene*, uint32_t> InvokeOnGetActiveSceneAndVersion() const noexcept
		{
			return OnGetActiveSceneAndVersion();
		}

	private:
		bool (ENGINE_CALL *OnSaveScene)(const std::filesystem::path&) = nullptr;
		bool (ENGINE_CALL *OnLoadScene)(const std::filesystem::path&) = nullptr;
		std::pair<Pitaya::Runtime::GameScene*, uint32_t> (ENGINE_CALL *OnGetActiveSceneAndVersion)() noexcept = nullptr;
	};

	template<>
	struct FuncTable<Pitaya::Runtime::VirtualMachine>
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
			if (!OnGetManagedMemoryStats) { throw std::runtime_error("Missing VirtualMachine::GetManagedMemoryStats function."); }
			return true;
		}
		inline void Nullify() noexcept
		{
			OnGetManagedMemoryStats = nullptr;
		}

	public:
		inline Pitaya::Runtime::ManagedMemoryStats InvokeOnGetManagedMemoryStats() const noexcept
		{
			return OnGetManagedMemoryStats();
		}

	private:
		Pitaya::Runtime::ManagedMemoryStats (ENGINE_CALL *OnGetManagedMemoryStats)() noexcept = nullptr;
	};
}

namespace Pitaya::Runtime
{
	inline bool SaveScene(const std::filesystem::path& path)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<GameWorld>().InvokeOnSaveScene(path);
	}
	// Replace the scene at the beginning of a frame, before collecting render items.
	inline bool LoadScene(const std::filesystem::path& path)
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<GameWorld>().InvokeOnLoadScene(path);
	}
	inline std::pair<Pitaya::Runtime::GameScene*, uint32_t> GetActiveSceneAndVersion() noexcept
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Runtime::GameWorld>().InvokeOnGetActiveSceneAndVersion();
	}
	inline ManagedMemoryStats GetManagedMemoryStats() noexcept
	{
		return Pitaya::Engine::Context::Instance().GetFuncTable<Pitaya::Runtime::VirtualMachine>().InvokeOnGetManagedMemoryStats();
	}
}

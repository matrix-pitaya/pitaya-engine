#pragma once

#include<Core/Allocate/Allocate.h>
#include<Core/PassKey/PassKey.h>
#include<Context/Common/Module.h>
#include<cstdint>
#include<filesystem>
#include<utility>

namespace Pitaya::Runtime
{
	class GameScene;
	class GameWorld
	{
	public:
		struct Factory
		{
			friend class Pitaya::Engine::Module<GameWorld>;
		private:
			static GameWorld* Create()
			{
				return PITAYA_NEW(GameWorld);
			}
			static void Destroy(GameWorld* gameWorld)
			{
				PITAYA_DELETE(gameWorld);
			}
			static bool Initialize(GameWorld* gameWorld)
			{
				return gameWorld->Initialize();
			}
			static void Release(GameWorld* gameWorld)
			{
				gameWorld->Release();
			}
			static bool Startup(GameWorld* gameWorld)
			{
				return gameWorld->Startup();
			}
			static void Shutdown(GameWorld*)
			{

			}
		};
		struct Callback
		{
			friend class Pitaya::Engine::Module<GameWorld>;
		private:
			static void OnCreateCompleted(GameWorld*) noexcept
			{

			}
			static void OnCreateFailed(GameWorld*) noexcept
			{

			}
			static void OnDestroyCompleted() noexcept
			{

			}
			static void OnDestroyFailed() noexcept
			{

			}
			static void OnInitializeCompleted(GameWorld*) noexcept
			{

			}
			static void OnInitializeFailed(GameWorld* gameWorld) noexcept
			{
				gameWorld->Release();
			}
			static void OnReleaseCompleted(GameWorld*) noexcept
			{

			}
			static void OnReleaseFailed(GameWorld*) noexcept
			{

			}
			static void OnStartupCompleted(GameWorld*) noexcept
			{

			}
			static void OnStartupFailed(GameWorld*) noexcept
			{

			}
			static void OnShutdownCompleted(GameWorld*) noexcept
			{

			}
			static void OnShutdownFailed(GameWorld*) noexcept
			{

			}
		};

	private:
		GameWorld() = default;
		~GameWorld() = default;

	public:
		GameWorld(const GameWorld&) = delete;
		GameWorld& operator=(const GameWorld&) = delete;
		GameWorld(GameWorld&&) = delete;
		GameWorld& operator=(GameWorld&&) = delete;

	private:
		bool Initialize();
		void Release();
		bool Startup();

	private:
		void ReplaceActiveScene(GameScene* scene) noexcept;

	public:
		void UpdateHierarchy(Pitaya::Core::PassKey<Pitaya::Engine::Engine>);
		void FlushDestroyQueue(Pitaya::Core::PassKey<Pitaya::Engine::Engine>);

	public:
		bool SaveScene(const std::filesystem::path& path);
		bool LoadScene(const std::filesystem::path& path);

	public:
		inline std::pair<GameScene*, uint32_t> GetActiveSceneAndVersion() const noexcept
		{
			return { activeScene, sceneVersion };
		}

	private:
		GameScene* activeScene = nullptr;
		uint32_t sceneVersion = 0;
	};
}

#pragma once

#include<Core/Allocate/Allocate.h>
#include<Core/PassKey/PassKey.h>
#include<Context/Common/Module.h>
#include<cstdint>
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
		};
		struct Callback
		{
			friend class Pitaya::Engine::Module<GameWorld>;
		private:
			static void OnCreateCompleted(GameWorld*) noexcept
			{

			}
			static void OnInitializeCompleted(GameWorld*) noexcept
			{

			}
			static void OnReleaseCompleted(GameWorld*) noexcept
			{

			}
			static void OnDestroyCompleted() noexcept
			{

			}
			static void OnCreateFailed(GameWorld*) noexcept
			{

			}
			static void OnInitializeFailed(GameWorld* gameWorld) noexcept
			{
				gameWorld->Release();
			}
			static void OnReleaseFailed(GameWorld*) noexcept
			{

			}
			static void OnDestroyFailed() noexcept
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

	private:
		void ReplaceActiveScene(GameScene* scene) noexcept;

	public:
		void UpdateHierarchy(Pitaya::Core::PassKey<Pitaya::Engine::Engine>);
		void FlushDestroyQueue(Pitaya::Core::PassKey<Pitaya::Engine::Engine>);

	public:
		inline GameScene* GetActiveScene() const noexcept
		{
			return activeScene;
		}
		inline std::pair<GameScene*, uint32_t> GetActiveSceneAndVersion() const noexcept
		{
			return { activeScene, sceneVersion };
		}

	private:
		GameScene* activeScene = nullptr;
		uint32_t sceneVersion = 0;
	};
}

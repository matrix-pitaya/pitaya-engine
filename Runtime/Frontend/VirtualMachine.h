#pragma once

#include<Core/Allocate/Allocate.h>
#include<Core/PassKey/PassKey.h>
#include<Core/Storage/Storage.h>
#include<Core/Utils/File.h>
#include<Context/Common/Module.h>
#include<Engine/Common/PlayModeRequest.h>
#include<Game/Common/FuncTable.h>
#include<Game/Component/Script.h>
#include<Game/Scene/Scene.h>
#include<Hook/def.h>
#include<Log/Common/FuncTable.h>

#include<entt/container/dense_map.hpp>
#include<cstdint>
#include<filesystem>
#include<functional>
#include<set>
#include<string>
#include<string_view>

namespace Pitaya::Runtime
{
	class VirtualMachine
	{
	public:
		struct Factory
		{
			friend class Pitaya::Engine::Module<VirtualMachine>;
		private:
			static VirtualMachine* Create()
			{
				return PITAYA_NEW(VirtualMachine);
			}
			static void Destroy(VirtualMachine* virtualMachine)
			{
				PITAYA_DELETE(virtualMachine);
			}
		};
		struct Lifecycle
		{
			friend class Pitaya::Engine::Module<VirtualMachine>;
		private:
			static bool Initialize(VirtualMachine* virtualMachine)
			{
				return virtualMachine->Initialize();
			}
			static void Release(VirtualMachine* virtualMachine)
			{
				virtualMachine->Release();
			}
		};

	public:
		enum class Callback : uint8_t
		{
			Awake,
			OnEnable,
			Start,
			BeginFrame,
			FixedUpdate,
			Update,
			LateUpdate,
			EndFrame,
			OnDisable,
			OnDestroy,
		};

	private:
		class ScriptSession
		{
		private:
			struct Instance
			{
				std::string_view TypeName;
				uint32_t Handle = 0;
				bool Enabled = false;
				bool Started = false;
			};

		public:
			inline void Begin() noexcept
			{
				active = true;
			}
			inline void End(VirtualMachine* virtualMachine) noexcept
			{
				active = false;
				ClearInstances(virtualMachine);
				scene = nullptr;
			}
			inline void Invoke(VirtualMachine* virtualMachine, Callback callback)
			{
				if (!active)
					return;

				auto* activeScene = Pitaya::Game::GetActiveScene();
				if (activeScene != scene)
				{
					ClearInstances(virtualMachine);
					scene = activeScene;
				}

				if (!scene)
					return;

				if (callback == Callback::BeginFrame)
					Synchronize(virtualMachine);

				for (const auto& [entity, instance] : instances)
				{
					if (instance.Enabled && scene->ECS.HasComponent<Pitaya::Game::Script>(entity) && !scene->ECS.HasComponent<Pitaya::Game::Disabled>(entity))
						virtualMachine->InvokeScriptInstanceInContext(instance.Handle, callback);
				}
			}

		private:
			inline void DisableInstance(VirtualMachine* virtualMachine, Instance& instance) noexcept
			{
				if (!instance.Enabled)
					return;

				instance.Enabled = false;
				virtualMachine->InvokeScriptInstanceInContext(instance.Handle, Callback::OnDisable);
			}
			inline void DestroyInstance(VirtualMachine* virtualMachine, Instance& instance) noexcept
			{
				if (!instance.Handle)
					return;

				DisableInstance(virtualMachine, instance);
				virtualMachine->InvokeScriptInstanceInContext(instance.Handle, Callback::OnDestroy);
				virtualMachine->DestroyScriptInstanceInContext(instance.Handle);
				instance.Handle = 0;
				instance.Started = false;
			}
			inline void ClearInstances(VirtualMachine* virtualMachine) noexcept
			{
				for (auto [entity, instance] : instances)
					DestroyInstance(virtualMachine, instance);

				instances.clear();
				typeNames.clear();
			}
			inline void Synchronize(VirtualMachine* virtualMachine)
			{
				auto& ecs = scene->ECS;
				for (auto it = instances.begin(); it != instances.end();)
				{
					const auto* binding = ecs.GetComponent<Pitaya::Game::Script>(it->first);
					if (binding && binding->GetScriptTypeName() == it->second.TypeName)
					{
						if (it->second.Enabled && ecs.HasComponent<Pitaya::Game::Disabled>(it->first))
							DisableInstance(virtualMachine, it->second);

						++it;
						continue;
					}

					DestroyInstance(virtualMachine, it->second);
					it = instances.erase(it);
				}

				for (const auto [entity, binding] : ecs.GetView<Pitaya::Game::Script>(entt::exclude<Pitaya::Game::Disabled>).each())
				{
					const auto className = binding.GetScriptTypeName();
					if (className.empty())
						continue;

					auto [it, inserted] = instances.try_emplace(entity);
					auto& instance = it->second;
					if (inserted)
					{
						auto typeName = typeNames.lower_bound(className);
						if (typeName == typeNames.end() || *typeName != className)
							typeName = typeNames.emplace_hint(typeName, className);

						instance.TypeName = *typeName;
						instance.Handle = virtualMachine->CreateScriptInstanceInContext(className);
						if (instance.Handle && !virtualMachine->InvokeScriptInstanceInContext(instance.Handle, Callback::Awake))
							DestroyInstance(virtualMachine, instance);
					}

					if (!instance.Handle || instance.Enabled)
						continue;

					instance.Enabled = true;
					if (!virtualMachine->InvokeScriptInstanceInContext(instance.Handle, Callback::OnEnable))
						DestroyInstance(virtualMachine, instance);
				}

				// Start runs after all eligible instances have been enabled.
				for (auto [entity, instance] : instances)
				{
					if (!instance.Enabled || instance.Started)
						continue;

					instance.Started = true;
					if (!virtualMachine->InvokeScriptInstanceInContext(instance.Handle, Callback::Start))
						DestroyInstance(virtualMachine, instance);
				}
			}

		private:
			std::set<std::string, std::less<>> typeNames;
			entt::dense_map<entt::entity, Instance> instances;
			Pitaya::Game::Scene* scene = nullptr;
			bool active = false;
		};

	private:
		VirtualMachine() = default;
		~VirtualMachine() = default;

	public:
		VirtualMachine(const VirtualMachine&) = delete;
		VirtualMachine& operator=(const VirtualMachine&) = delete;
		VirtualMachine(VirtualMachine&&) = delete;
		VirtualMachine& operator=(VirtualMachine&&) = delete;

	private:
		inline bool Initialize()
		{
			if (isInitialized)
				return true;

			isInitialized = InitializeVirtualMachineContext();
			return isInitialized;
		}
		inline void Release() noexcept
		{
			if (!isInitialized)
				return;

			// The virtual machine is released at process shutdown.
			UnloadProgram();
			ReleaseVirtualMachineContext();
			isInitialized = false;
		}

	private:
		inline bool LoadProgram(const std::filesystem::path& path)
		{
			if (!isInitialized || !LoadProgramInContext(path))
				return false;

			scriptSession.Begin();
			return true;
		}
		inline void UnloadProgram() noexcept
		{
			if (!isInitialized)
				return;

			scriptSession.End(this);
			UnloadProgramInContext();
		}

	public:
		inline bool HandlePlayModeRequest(Pitaya::Core::PassKey<Pitaya::Engine::Engine>, Pitaya::Engine::PlayModeRequest request)
		{
			if (request == Pitaya::Engine::PlayModeRequest::Stop)
			{
				UnloadProgram();
				return true;
			}

			if (request != Pitaya::Engine::PlayModeRequest::Play)
				return true;

			std::error_code error;
			const auto path = Pitaya::Core::GetWorkspace() / "lib" / "GameLogic.dll";
			const bool exists = std::filesystem::exists(path, error);
			if (error)
			{
				Pitaya::Log::Error("Failed to check script program {}: {}", path.string(), error.message());
				return false;
			}

			return !exists || LoadProgram(path);
		}
		inline void InvokeFrameCallback(Pitaya::Core::PassKey<Pitaya::Engine::Engine>, Callback callback)
		{
			scriptSession.Invoke(this, callback);
		}

	private:
		bool InitializeVirtualMachineContext();
		void ReleaseVirtualMachineContext() noexcept;
		bool LoadProgramInContext(const std::filesystem::path& path);
		void UnloadProgramInContext() noexcept;
		uint32_t CreateScriptInstanceInContext(std::string_view className);
		void DestroyScriptInstanceInContext(uint32_t handle) noexcept;
		bool InvokeScriptInstanceInContext(uint32_t handle, Callback callback);

	private:
		Pitaya::Core::Storage<sizeof(void*)> backendStorage;
		ScriptSession scriptSession;
		bool isInitialized = false;
	};
}

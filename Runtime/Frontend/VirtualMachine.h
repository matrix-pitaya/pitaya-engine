#pragma once

#include<Core/Allocate/Allocate.h>
#include<Core/PassKey/PassKey.h>
#include<Core/Storage/Storage.h>
#include<Core/Utils/File.h>
#include<Context/Common/Module.h>
#include<Engine/Common/GameplayRequest.h>
#include<Runtime/Common/FuncTable.h>
#include<Runtime/Component/Metadata.h>
#include<Runtime/Component/Script.h>
#include<Runtime/Component/Transform.h>
#include<Runtime/GameScene.h>
#include<Hook/def.h>
#include<Log/Common/FuncTable.h>

#include<eastl/string.h>
#include<eastl/string_view.h>
#include<eastl/unordered_map.h>
#include<entt/container/dense_map.hpp>
#include<cstdint>
#include<filesystem>
#include<functional>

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
			Invalid,
		};

	private:
		struct EntityHandle
		{
			uint32_t SceneVersion = 0;
			entt::entity Entity = entt::null;
		};
		struct ScriptType
		{
			static_assert(static_cast<uint32_t>(Callback::Invalid) <= 32);

			eastl::string_view Name;
			uint32_t BackendIndex = UINT32_MAX;
			uint32_t CallbackMask = 0;

			inline bool IsValid() const noexcept
			{
				return BackendIndex != UINT32_MAX;
			}
			inline bool HasCallback(Callback callback) const noexcept
			{
				const auto index = static_cast<uint32_t>(callback);
				return index < static_cast<uint32_t>(Callback::Invalid) && (CallbackMask & (1u << index)) != 0;
			}
		};

	private:
		class ScriptSession
		{
		private:
			struct Instance
			{
				const ScriptType* Type = nullptr;
				uint32_t Handle = 0;
				bool Enabled = false;
				bool Started = false;

				inline bool InvokeLifecycle(VirtualMachine* virtualMachine, Callback callback) const
				{
					if (!Type->HasCallback(callback))
						return true;

					return virtualMachine->InvokeScriptInstanceInContext(Type, Handle, callback);
				}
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
				sceneVersion = 0;
			}
			inline void Invoke(VirtualMachine* virtualMachine, Callback callback)
			{
				if (!active)
					return;

				const auto [scene, version] = Pitaya::Runtime::GetActiveSceneAndVersion();
				if (version != sceneVersion)
				{
					ClearInstances(virtualMachine);
					sceneVersion = version;
				}

				if (!scene)
					return;

				if (callback == Callback::BeginFrame)
					Synchronize(virtualMachine, scene);

				auto& ecs = scene->GetECS();
				for (const auto& [entity, instance] : instances)
				{
					if (!instance.Enabled || !instance.Type->HasCallback(callback))
						continue;

					if (ecs.HasComponent<Pitaya::Runtime::Script>(entity) && !ecs.HasComponent<Pitaya::Runtime::Disabled>(entity))
						virtualMachine->InvokeScriptInstanceInContext(instance.Type, instance.Handle, callback);
				}
			}

		private:
			inline void DisableInstance(VirtualMachine* virtualMachine, Instance& instance) noexcept
			{
				if (!instance.Enabled)
					return;

				instance.Enabled = false;
				instance.InvokeLifecycle(virtualMachine, Callback::OnDisable);
			}
			inline void DestroyInstance(VirtualMachine* virtualMachine, Instance& instance) noexcept
			{
				if (!instance.Handle)
					return;

				DisableInstance(virtualMachine, instance);
				instance.InvokeLifecycle(virtualMachine, Callback::OnDestroy);
				virtualMachine->DestroyScriptInstanceInContext(instance.Handle);
				instance.Handle = 0;
				instance.Started = false;
			}
			inline void ClearInstances(VirtualMachine* virtualMachine) noexcept
			{
				for (auto [entity, instance] : instances)
					DestroyInstance(virtualMachine, instance);

				instances.clear();
			}
			inline void Synchronize(VirtualMachine* virtualMachine, Pitaya::Runtime::GameScene* scene)
			{
				auto& ecs = scene->GetECS();
				for (auto it = instances.begin(); it != instances.end();)
				{
					const auto* binding = ecs.GetComponent<Pitaya::Runtime::Script>(it->first);
					if (binding && binding->GetScriptTypeName() == it->second.Type->Name)
					{
						if (it->second.Enabled && ecs.HasComponent<Pitaya::Runtime::Disabled>(it->first))
							DisableInstance(virtualMachine, it->second);

						++it;
						continue;
					}

					DestroyInstance(virtualMachine, it->second);
					it = instances.erase(it);
				}

				for (const auto [entity, binding] : ecs.GetView<Pitaya::Runtime::Script>(entt::exclude<Pitaya::Runtime::Disabled>).each())
				{
					const auto className = binding.GetScriptTypeName();
					if (className.empty())
						continue;

					auto [it, inserted] = instances.try_emplace(entity);
					auto& instance = it->second;
					if (inserted)
					{
						instance.Type = virtualMachine->GetScriptType(className);
						if (!instance.Type->IsValid())
							continue;

						instance.Handle = virtualMachine->CreateScriptInstanceInContext(instance.Type, EntityHandle{ sceneVersion, entity });
						if (instance.Handle && !instance.InvokeLifecycle(virtualMachine, Callback::Awake))
							DestroyInstance(virtualMachine, instance);
					}

					if (!instance.Handle || instance.Enabled)
						continue;

					instance.Enabled = true;
					if (!instance.InvokeLifecycle(virtualMachine, Callback::OnEnable))
						DestroyInstance(virtualMachine, instance);
				}

				// Start runs after all eligible instances have been enabled.
				for (auto [entity, instance] : instances)
				{
					if (!instance.Enabled || instance.Started)
						continue;

					instance.Started = true;
					if (!instance.InvokeLifecycle(virtualMachine, Callback::Start))
						DestroyInstance(virtualMachine, instance);
				}
			}

		private:
			entt::dense_map<entt::entity, Instance> instances;
			uint32_t sceneVersion = 0;
			bool active = false;
		};
		class ScriptBindings
		{
		public:
			enum class Result : int32_t
			{
				Success,
				Unavailable,
			};

		private:
			template<typename T>
			static inline Result GetComponent(EntityHandle handle, T*& component) noexcept
			{
				const auto [scene, version] = Pitaya::Runtime::GetActiveSceneAndVersion();
				if (!scene || version != handle.SceneVersion)
					return Result::Unavailable;

				component = scene->GetECS().GetComponent<T>(handle.Entity);
				return component ? Result::Success : Result::Unavailable;
			}

		public:
			static inline Result CheckEntity(EntityHandle handle) noexcept
			{
				Pitaya::Runtime::Metadata* metadata = nullptr;
				return GetComponent(handle, metadata);
			}
			static inline Result GetEntityName(EntityHandle handle, const char*& name) noexcept
			{
				Pitaya::Runtime::Metadata* metadata = nullptr;
				const auto result = GetComponent(handle, metadata);
				if (result == Result::Success)
					name = metadata->GetName().data();

				return result;
			}
			static inline Result GetLocalPosition(EntityHandle handle, glm::vec3& position) noexcept
			{
				Pitaya::Runtime::Transform* transform = nullptr;
				const auto result = GetComponent(handle, transform);
				if (result == Result::Success)
					position = transform->GetLocalPosition();

				return result;
			}
			static inline Result SetLocalPosition(EntityHandle handle, glm::vec3 position) noexcept
			{
				Pitaya::Runtime::Transform* transform = nullptr;
				const auto result = GetComponent(handle, transform);
				if (result == Result::Success)
					transform->SetLocalPosition(position);

				return result;
			}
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
			scriptTypes.clear();
			UnloadProgramInContext();
		}
		inline const ScriptType* GetScriptType(eastl::string_view name)
		{
			auto [it, inserted] = scriptTypes.try_emplace(name);
			auto& type = it->second;
			if (inserted)
			{
				// The key owns the name until program unload, including failed lookups.
				type.Name = it->first;
				ResolveScriptTypeInContext(&type);
			}
			return &type;
		}

	public:
		inline bool HandleGameplayRequest(Pitaya::Core::PassKey<Pitaya::Engine::Engine>, Pitaya::Engine::GameplayRequest request)
		{
			if (request == Pitaya::Engine::GameplayRequest::Stop)
			{
				UnloadProgram();
				return true;
			}

			if (request != Pitaya::Engine::GameplayRequest::Play)
				return true;

			std::error_code error;
			const auto path = Pitaya::Core::GetWorkspace() / "lib" / "GameLogic.dll";
			const bool exists = std::filesystem::exists(path, error);
			if (error)
			{
				Pitaya::Log::Error("Failed to check script program {}: {}", path.string(), error.message());
				return false;
			}

			if (exists)
				return LoadProgram(path);

			// Workspaces without scripts can run without a game assembly.
			if (auto* scene = Pitaya::Runtime::GetActiveScene())
			{
				for (const auto [entity, script] : scene->GetECS().GetView<Pitaya::Runtime::Script>().each())
				{
					if (script.GetScriptTypeName().empty())
						continue;

					Pitaya::Log::Error("Cannot load script {}. Missing assembly {}", script.GetScriptTypeName(), path.string());
					return false;
				}
			}

			return true;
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
		void ResolveScriptTypeInContext(ScriptType* type);
		uint32_t CreateScriptInstanceInContext(const ScriptType* type, EntityHandle owner);
		void DestroyScriptInstanceInContext(uint32_t handle) noexcept;
		bool InvokeScriptInstanceInContext(const ScriptType* type, uint32_t handle, Callback callback);

	private:
		bool isInitialized = false;
		Pitaya::Core::Storage<sizeof(void*)> backendStorage;
		Pitaya::Runtime::VirtualMachine::ScriptSession scriptSession;
		eastl::unordered_map<eastl::string, ScriptType, eastl::transparent_string_hash, std::equal_to<>> scriptTypes;
	};
}

#pragma once

#include<Core/Allocate/Allocate.h>
#include<Core/PassKey/PassKey.h>
#include<Core/Storage/Storage.h>
#include<Core/Utils/Path.h>
#include<IO/Common/FuncTable.h>
#include<Context/Common/Module.h>
#include<Engine/Common/GameplayRequest.h>
#include<Runtime/Common/FuncTable.h>
#include<Runtime/Common/ManagedMemoryStats.h>
#include<Runtime/Component/Metadata.h>
#include<Runtime/Component/Script.h>
#include<Runtime/Component/Transform.h>
#include<Runtime/GameScene.h>
#include<Hook/def.h>
#include<Log/Common/FuncTable.h>

#include<eastl/fixed_vector.h>
#include<eastl/string.h>
#include<eastl/string_view.h>
#include<eastl/unordered_map.h>
#include<entt/container/dense_map.hpp>
#include<algorithm>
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
			static bool Initialize(VirtualMachine* virtualMachine)
			{
				return virtualMachine->Initialize();
			}
			static void Release(VirtualMachine* virtualMachine)
			{
				virtualMachine->Release();
			}
			static bool Startup(VirtualMachine* virtualMachine)
			{
				return virtualMachine->Startup();
			}
			static void Shutdown(VirtualMachine* virtualMachine)
			{
				virtualMachine->Shutdown();
			}
		};
		struct Callback
		{
			friend class Pitaya::Engine::Module<VirtualMachine>;
		private:
			static void OnCreateCompleted(VirtualMachine*) noexcept
			{

			}
			static void OnCreateFailed(VirtualMachine*) noexcept
			{

			}
			static void OnDestroyCompleted() noexcept
			{

			}
			static void OnDestroyFailed() noexcept
			{

			}
			static void OnInitializeCompleted(VirtualMachine*) noexcept
			{

			}
			static void OnInitializeFailed(VirtualMachine*) noexcept
			{

			}
			static void OnReleaseCompleted(VirtualMachine*) noexcept
			{

			}
			static void OnReleaseFailed(VirtualMachine*) noexcept
			{

			}
			static void OnStartupCompleted(VirtualMachine*) noexcept
			{

			}
			static void OnStartupFailed(VirtualMachine* virtualMachine) noexcept
			{
				virtualMachine->Shutdown();
			}
			static void OnShutdownCompleted(VirtualMachine*) noexcept
			{

			}
			static void OnShutdownFailed(VirtualMachine*) noexcept
			{

			}
		};

	public:
		enum class ScriptCallback : uint8_t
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
			static_assert(static_cast<uint32_t>(ScriptCallback::Invalid) <= 32);

			eastl::string_view Name;
			uint32_t BackendIndex = UINT32_MAX;
			uint32_t CallbackMask = 0;

			inline bool IsValid() const noexcept
			{
				return BackendIndex != UINT32_MAX;
			}
			inline bool HasCallback(ScriptCallback callback) const noexcept
			{
				const auto index = static_cast<uint32_t>(callback);
				return index < static_cast<uint32_t>(ScriptCallback::Invalid) && (CallbackMask & (1u << index)) != 0;
			}
		};

	private:
		class ScriptSession
		{
		private:
			struct Instance
			{
				Pitaya::Core::GUID BindingId;
				const ScriptType* Type = nullptr;
				uint32_t Handle = 0;
				bool Enabled = false;
				bool Started = false;

				inline bool InvokeLifecycle(VirtualMachine* virtualMachine, ScriptCallback callback) const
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
			inline void Synchronize(VirtualMachine* virtualMachine)
			{
				if (!active)
					return;

				// Publish input and time before Awake, OnEnable and Start.
				if (!virtualMachine->SynchronizeFrameInContext())
				{
					End(virtualMachine);
					return;
				}

				const auto [scene, version] = Pitaya::Runtime::GetActiveSceneAndVersion();
				if (version != sceneVersion)
				{
					ClearInstances(virtualMachine);
					sceneVersion = version;
				}

				if (scene)
					SynchronizeInstances(virtualMachine, scene);
			}
			inline void Invoke(VirtualMachine* virtualMachine, ScriptCallback callback) const
			{
				if (!active || instances.empty())
					return;

				// A scene change between callbacks invalidates this frame's instances.
				const auto [scene, version] = Pitaya::Runtime::GetActiveSceneAndVersion();
				if (!scene || version != sceneVersion)
					return;

				auto& ecs = scene->GetECS();
				for (const auto& [entity, group] : instances)
				{
					if (!ecs.HasComponent<Pitaya::Runtime::Script>(entity) || ecs.HasComponent<Pitaya::Runtime::Disabled>(entity))
						continue;

					for (const auto& instance : group)
					{
						if (instance.Enabled && instance.Type->HasCallback(callback))
							virtualMachine->InvokeScriptInstanceInContext(instance.Type, instance.Handle, callback);
					}
				}
			}

		private:
			inline void DisableInstance(VirtualMachine* virtualMachine, Instance& instance) noexcept
			{
				if (!instance.Enabled)
					return;

				instance.Enabled = false;
				instance.InvokeLifecycle(virtualMachine, ScriptCallback::OnDisable);
			}
			inline void DestroyInstance(VirtualMachine* virtualMachine, Instance& instance) noexcept
			{
				if (!instance.Handle)
					return;

				DisableInstance(virtualMachine, instance);
				instance.InvokeLifecycle(virtualMachine, ScriptCallback::OnDestroy);
				virtualMachine->DestroyScriptInstanceInContext(instance.Handle);
				instance.Handle = 0;
				instance.Started = false;
			}
			inline void ClearInstances(VirtualMachine* virtualMachine) noexcept
			{
				for (auto [entity, group] : instances)
				{
					for (auto& instance : group)
					{
						DestroyInstance(virtualMachine, instance);
					}
				}

				instances.clear();
			}
			inline void SynchronizeInstances(VirtualMachine* virtualMachine, Pitaya::Runtime::GameScene* scene)
			{
				auto& ecs = scene->GetECS();
				for (auto it = instances.begin(); it != instances.end();)
				{
					const auto* binding = ecs.GetComponent<Pitaya::Runtime::Script>(it->first);
					auto& group = it->second;
					const bool disabled = ecs.HasComponent<Pitaya::Runtime::Disabled>(it->first);
					for (auto instance = group.begin(); instance != group.end();)
					{
						// Only search the other slots when the order changed.
						const auto index = static_cast<std::size_t>(instance - group.begin());
						const auto& id = instance->BindingId;
						if (!binding || (binding->GetScriptId(index) != id && !binding->HasScriptId(id)))
						{
							DestroyInstance(virtualMachine, *instance);
							instance = group.erase(instance);
							continue;
						}

						if (disabled)
							DisableInstance(virtualMachine, *instance);
						++instance;
					}

					if (group.empty())
					{
						it = instances.erase(it);
					}
					else
					{
						++it;
					}
				}

				for (const auto [entity, binding] : ecs.GetView<Pitaya::Runtime::Script>(entt::exclude<Pitaya::Runtime::Disabled>).each())
				{
					if (binding.GetScriptCount() == 0)
						continue;

					auto& group = instances[entity];
					for (std::size_t i = 0; i < binding.GetScriptCount(); ++i)
					{
						// Removing one copy of a script must not reset another copy.
						const auto id = binding.GetScriptId(i);
						auto match = std::find_if(group.begin() + i, group.end(),
							[&id](const Instance& instance) { return instance.BindingId == id; });
						if (match == group.end())
						{
							auto& created = *group.emplace(group.begin() + i);
							created.BindingId = id;
							created.Type = virtualMachine->GetScriptType(binding.GetScriptTypeName(i));
							if (!created.Type->IsValid())
								continue;

							created.Handle = virtualMachine->CreateScriptInstanceInContext(created.Type, EntityHandle{ sceneVersion, entity });
							if (created.Handle && !created.InvokeLifecycle(virtualMachine, ScriptCallback::Awake))
								DestroyInstance(virtualMachine, created);
						}
						else if (match != group.begin() + i)
						{
							std::iter_swap(group.begin() + i, match);
						}

						auto& instance = group[i];
						if (!instance.Handle || instance.Enabled)
							continue;

						instance.Enabled = true;
						if (!instance.InvokeLifecycle(virtualMachine, ScriptCallback::OnEnable))
							DestroyInstance(virtualMachine, instance);
					}
				}

				// Start runs after all eligible instances have been enabled.
				for (auto [entity, group] : instances)
				{
					for (auto& instance : group)
					{
						if (!instance.Enabled || instance.Started)
							continue;

						instance.Started = true;
						if (!instance.InvokeLifecycle(virtualMachine, ScriptCallback::Start))
							DestroyInstance(virtualMachine, instance);
					}
				}
			}

		private:
			entt::dense_map<entt::entity, eastl::fixed_vector<Instance, 1>> instances;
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
			static inline GameScene* ResolveEntityScene(EntityHandle handle) noexcept
			{
				const auto [scene, version] = Pitaya::Runtime::GetActiveSceneAndVersion();
				return version == handle.SceneVersion ? scene : nullptr;
			}
			template<typename T>
			static inline Result GetComponent(EntityHandle handle, T*& component) noexcept
			{
				auto* scene = ResolveEntityScene(handle);
				if (!scene)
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
			static inline Result SetEntityName(EntityHandle handle, eastl::string_view name)
			{
				Pitaya::Runtime::Metadata* metadata = nullptr;
				const auto result = GetComponent(handle, metadata);
				if (result == Result::Success)
					metadata->SetName(name);

				return result;
			}
			static inline Result GetActiveSelf(EntityHandle handle, bool& active) noexcept
			{
				Pitaya::Runtime::Metadata* metadata = nullptr;
				const auto result = GetComponent(handle, metadata);
				if (result == Result::Success)
					active = metadata->IsActive();

				return result;
			}
			static inline Result GetActiveInHierarchy(EntityHandle handle, bool& active) noexcept
			{
				auto* scene = ResolveEntityScene(handle);
				if (!scene || !scene->GetECS().HasComponent<Pitaya::Runtime::Metadata>(handle.Entity))
					return Result::Unavailable;

				active = !scene->GetECS().HasComponent<Pitaya::Runtime::Disabled>(handle.Entity);
				return Result::Success;
			}
			static inline Result SetActive(EntityHandle handle, bool active) noexcept
			{
				Pitaya::Runtime::Metadata* metadata = nullptr;
				const auto result = GetComponent(handle, metadata);
				if (result == Result::Success)
					metadata->SetActive(active);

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
			return InitializeVirtualMachineContext();
		}
		inline void Release() noexcept
		{
			ReleaseVirtualMachineContext();
		}
		inline bool Startup()
		{
			// A failed Play request leaves the VM available for a later request.
			if (INVOKE_SHOULDRUNGAMEPLAY_HOOK)
				Play();

			return true;
		}
		inline void Shutdown() noexcept
		{
			Stop();
		}

	private:
		inline bool Play()
		{
			const auto path = Pitaya::IO::GetRoot(Pitaya::IO::Directory::Workspace) / "lib" / "GameLogic.dll";
			uintmax_t size;
			const auto status = Pitaya::IO::GetFileSize(path, size);
			if (status != Pitaya::IO::FileResult::Success && status != Pitaya::IO::FileResult::NotFound)
			{
				Pitaya::Log::Error("Failed to check script program {}", Pitaya::Core::ToUTF8(path));
				return false;
			}

			if (status == Pitaya::IO::FileResult::Success)
			{
				if (!LoadProgramInContext(path))
					return false;

				scriptSession.Begin();
				return true;
			}

			// Workspaces without scripts can run without a game assembly.
			if (const auto [scene, version] = Pitaya::Runtime::GetActiveSceneAndVersion(); scene)
			{
				for (const auto [entity, script] : scene->GetECS().GetView<Pitaya::Runtime::Script>().each())
				{
					if (script.GetScriptTypeName().empty())
						continue;

					Pitaya::Log::Error("Cannot load script {}. Missing assembly {}", script.GetScriptTypeName(), Pitaya::Core::ToUTF8(path));
					return false;
				}
			}

			return true;
		}
		inline void Stop() noexcept
		{
			scriptSession.End(this);
			scriptTypes.clear();
			UnloadProgramInContext();
		}

	private:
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
			switch (request)
			{
				case Pitaya::Engine::GameplayRequest::Play:
					return Play();

				case Pitaya::Engine::GameplayRequest::Stop:
					Stop();
					return true;

				// Engine controls frame callbacks while the script session stays loaded.
				case Pitaya::Engine::GameplayRequest::Pause:
				case Pitaya::Engine::GameplayRequest::Resume:
				case Pitaya::Engine::GameplayRequest::None:
					return true;
			}

			return false;
		}
		inline void Synchronize(Pitaya::Core::PassKey<Pitaya::Engine::Engine>)
		{
			scriptSession.Synchronize(this);
		}
		inline void InvokeFrameCallback(Pitaya::Core::PassKey<Pitaya::Engine::Engine>, ScriptCallback callback)
		{
			scriptSession.Invoke(this, callback);
		}
		inline ManagedMemoryStats GetManagedMemoryStats() const noexcept
		{
			return GetManagedMemoryStatsInContext();
		}

	private:
		bool InitializeVirtualMachineContext();
		void ReleaseVirtualMachineContext() noexcept;
		ManagedMemoryStats GetManagedMemoryStatsInContext() const noexcept;
		bool LoadProgramInContext(const std::filesystem::path& path);
		void UnloadProgramInContext() noexcept;
		bool SynchronizeFrameInContext();
		void ResolveScriptTypeInContext(ScriptType* type);
		uint32_t CreateScriptInstanceInContext(const ScriptType* type, EntityHandle owner);
		void DestroyScriptInstanceInContext(uint32_t handle) noexcept;
		bool InvokeScriptInstanceInContext(const ScriptType* type, uint32_t handle, ScriptCallback callback);

	private:
		Pitaya::Core::Storage<sizeof(void*)> backendStorage;
		Pitaya::Runtime::VirtualMachine::ScriptSession scriptSession;
		eastl::unordered_map<eastl::string, ScriptType, eastl::transparent_string_hash, std::equal_to<>> scriptTypes;
	};
}

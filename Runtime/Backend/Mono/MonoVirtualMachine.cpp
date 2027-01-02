#include<Runtime/Frontend/VirtualMachine.h>
#include<Core/Utils/Path.h>
#include<IO/Common/FuncTable.h>
#include<Input/Common/FuncTable.h>
#include<Log/Common/FuncTable.h>
#include<Time/Common/FuncTable.h>

#include<eastl/string.h>
#include<eastl/string_view.h>
#include<eastl/vector.h>

#include<array>
#include<initializer_list>
#include<memory>

#if defined(PITAYA_RUNTIME_MONO)
#include<mono/jit/jit.h>
#include<mono/metadata/appdomain.h>
#include<mono/metadata/assembly.h>
#include<mono/metadata/attrdefs.h>
#include<mono/metadata/class.h>
#include<mono/metadata/loader.h>
#include<mono/metadata/metadata.h>
#include<mono/metadata/mono-gc.h>
#include<mono/metadata/object.h>
#include<mono/metadata/reflection.h>
#include<mono/metadata/row-indexes.h>

namespace
{
	struct MonoScriptType
	{
		MonoClass* Class = nullptr;
		MonoMethod* Constructor = nullptr;
		MonoMethod* Bind = nullptr;
		std::array<MonoMethod*, static_cast<uint32_t>(Pitaya::Runtime::VirtualMachine::ScriptCallback::Invalid)> Callbacks = {};
	};
	struct MonoVirtualMachine
	{
		MonoDomain* RootDomain = nullptr;
		MonoDomain* ProgramDomain = nullptr;
		MonoImage* ProgramImage = nullptr;
		MonoMethod* BindBehaviour = nullptr;
		MonoMethod* SynchronizeInput = nullptr;
		MonoMethod* SynchronizeTime = nullptr;
		eastl::vector<MonoScriptType> ScriptTypes;
	};
	struct MonoVirtualMachineContext
	{
		MonoVirtualMachine* VirtualMachine = nullptr;
	};
	struct MonoVector3
	{
		float X, Y, Z;
	};

	// C# stores the scene version and the complete EnTT identifier in one ulong.
	static_assert(sizeof(entt::entity) == sizeof(uint32_t));

	bool HasGenericParameters(MonoImage* image, uint32_t token)
	{
		const auto* parameters = mono_image_get_table_info(image, MONO_TABLE_GENERICPARAM);
		const auto tag = mono_metadata_token_table(token) == MONO_TABLE_METHOD
			? MONO_TYPEORMETHOD_METHOD : MONO_TYPEORMETHOD_TYPE;
		const auto owner = (mono_metadata_token_index(token) << MONO_TYPEORMETHOD_BITS) | static_cast<uint32_t>(tag);
		const int parameterCount = mono_table_info_get_rows(parameters);
		for (int row = 0; row < parameterCount; ++row)
		{
			if (mono_metadata_decode_row_col(parameters, row, MONO_GENERICPARAM_OWNER) == owner)
				return true;
		}
		return false;
	}
	MonoMethod* FindCoreMethod(MonoImage* image, const char* typeName, const char* name,
		bool instance, std::initializer_list<MonoTypeEnum> parameters)
	{
		auto* type = mono_class_from_name(image, "Pitaya", typeName);
		auto* method = type ? mono_class_get_method_from_name(type, name, static_cast<int>(parameters.size())) : nullptr;
		auto* signature = method ? mono_method_signature(method) : nullptr;
		if (!signature || (mono_signature_is_instance(signature) != 0) != instance ||
			mono_type_get_type(mono_signature_get_return_type(signature)) != MONO_TYPE_VOID)
			return nullptr;

		void* iterator = nullptr;
		for (const auto expected : parameters)
		{
			auto* parameter = mono_signature_get_params(signature, &iterator);
			if (!parameter || mono_type_is_byref(parameter) || mono_type_get_type(parameter) != expected)
				return nullptr;
		}
		return method;
	}
	MonoMethod* FindInstanceMethod(MonoClass* type, eastl::string_view name)
	{
		void* methods = nullptr;
		while (auto* method = mono_class_get_methods(type, &methods))
		{
			if (name != mono_method_get_name(method) || (mono_method_get_flags(method, nullptr) & (MONO_METHOD_ATTR_STATIC | MONO_METHOD_ATTR_ABSTRACT)))
				continue;

			auto* signature = mono_method_signature(method);
			if (!signature || mono_signature_get_param_count(signature) != 0 ||
				mono_type_get_type(mono_signature_get_return_type(signature)) != MONO_TYPE_VOID ||
				HasGenericParameters(mono_class_get_image(type), mono_method_get_token(method)))
				continue;

			return method;
		}

		return nullptr;
	}
	MonoMethod* FindCallback(MonoClass* type, eastl::string_view name)
	{
		for (auto* current = type; current; current = mono_class_get_parent(current))
		{
			if (auto* method = FindInstanceMethod(current, name))
				return method;
		}
		return nullptr;
	}
	bool InvokeManagedMethod(MonoMethod* method, MonoObject* object, void** arguments = nullptr)
	{
		MonoObject* exception = nullptr;
		mono_runtime_invoke(method, object, arguments, &exception);
		if (!exception) { return true; }

		MonoObject* formatException = nullptr;
		auto* description = mono_object_to_string(exception, &formatException);
		auto* message = description && !formatException ? mono_string_to_utf8(description) : nullptr;
		Pitaya::Log::Error("Managed exception in {}.{}: {}", mono_class_get_name(mono_method_get_class(method)),
			mono_method_get_name(method), message ? message : mono_class_get_name(mono_object_get_class(exception)));
		if (message) { mono_free(message); }
		return false;
	}
}

bool Pitaya::Runtime::VirtualMachine::InitializeVirtualMachineContext()
{
	const auto& executableDirectory = Pitaya::IO::GetRoot(Pitaya::IO::Directory::Executable);
	const auto monoDirectory = executableDirectory / "mono";
	const auto libraryDirectory = Pitaya::Core::ToUTF8(monoDirectory / "lib");
	const auto configDirectory = Pitaya::Core::ToUTF8(monoDirectory / "etc");
#if defined(PITAYA_PLATFORM_WINDOWS)
	constexpr char pathSeparator = ';';
#else
	constexpr char pathSeparator = ':';
#endif
	const auto assemblyPaths = Pitaya::Core::ToUTF8(executableDirectory) + pathSeparator + Pitaya::Core::ToUTF8(Pitaya::IO::GetRoot(Pitaya::IO::Directory::Workspace) / "lib");
	mono_set_dirs(libraryDirectory.c_str(), configDirectory.c_str());
	mono_set_assemblies_path(assemblyPaths.c_str());

	auto* virtualMachine = Pitaya::Core::New<MonoVirtualMachine>();
	virtualMachine->RootDomain = mono_jit_init("PitayaScriptJIT");
	if (!virtualMachine->RootDomain)
	{
		Pitaya::Core::Delete(virtualMachine);
		Pitaya::Log::Error("Failed to initialize the Mono runtime.");
		return false;
	}

	struct InternalCalls
	{
		static void WriteLog(Pitaya::Log::LogLevel level, MonoString* message) noexcept
		{
			if (!message)
				return;

			auto* text = mono_string_to_utf8(message);
			if (!text)
				return;

			Pitaya::Log::Write(level, text);
			mono_free(text);
		}
		static void LogInfo(MonoString* message) noexcept
		{
			WriteLog(Pitaya::Log::LogLevel::Info, message);
		}
		static void LogWarning(MonoString* message) noexcept
		{
			WriteLog(Pitaya::Log::LogLevel::Warning, message);
		}
		static void LogDebug(MonoString* message) noexcept
		{
			WriteLog(Pitaya::Log::LogLevel::Debug, message);
		}
		static void LogError(MonoString* message) noexcept
		{
			WriteLog(Pitaya::Log::LogLevel::Error, message);
		}
		static constexpr EntityHandle UnpackEntityHandle(uint64_t id) noexcept
		{
			return { static_cast<uint32_t>(id >> 32), static_cast<entt::entity>(id) };
		}
		static ScriptBindings::Result CheckEntity(uint64_t id) noexcept
		{
			return ScriptBindings::CheckEntity(UnpackEntityHandle(id));
		}
		static MonoString* ReadName(uint64_t id, ScriptBindings::Result* result) noexcept
		{
			const char* name = nullptr;
			*result = ScriptBindings::GetEntityName(UnpackEntityHandle(id), name);
			return name ? mono_string_new(mono_domain_get(), name) : nullptr;
		}
		static ScriptBindings::Result WriteName(uint64_t id, MonoString* value) noexcept
		{
			auto* name = value ? mono_string_to_utf8(value) : nullptr;
			if (!name)
				return ScriptBindings::Result::Unavailable;

			ScriptBindings::Result result;
			try
			{
				result = ScriptBindings::SetEntityName(UnpackEntityHandle(id), name);
			}
			catch (const std::bad_alloc&)
			{
				result = ScriptBindings::Result::Unavailable;
			}
			mono_free(name);
			return result;
		}
		static ScriptBindings::Result ReadActiveSelf(uint64_t id, int32_t* value) noexcept
		{
			bool active = false;
			const auto result = ScriptBindings::GetActiveSelf(UnpackEntityHandle(id), active);
			*value = active;
			return result;
		}
		static ScriptBindings::Result ReadActiveInHierarchy(uint64_t id, int32_t* value) noexcept
		{
			bool active = false;
			const auto result = ScriptBindings::GetActiveInHierarchy(UnpackEntityHandle(id), active);
			*value = active;
			return result;
		}
		static ScriptBindings::Result WriteActive(uint64_t id, int32_t value) noexcept
		{
			return ScriptBindings::SetActive(UnpackEntityHandle(id), value != 0);
		}
		static ScriptBindings::Result ReadLocalPosition(uint64_t id, MonoVector3* value) noexcept
		{
			glm::vec3 position;
			const auto result = ScriptBindings::GetLocalPosition(UnpackEntityHandle(id), position);
			if (result == ScriptBindings::Result::Success)
				*value = { position.x, position.y, position.z };

			return result;
		}
		static ScriptBindings::Result WriteLocalPosition(uint64_t id, const MonoVector3* value) noexcept
		{
			return ScriptBindings::SetLocalPosition(UnpackEntityHandle(id), { value->X, value->Y, value->Z });
		}
	};

	mono_add_internal_call("Pitaya.Core.Log::Info(string)", reinterpret_cast<const void*>(&InternalCalls::LogInfo));
	mono_add_internal_call("Pitaya.Core.Log::Warning(string)", reinterpret_cast<const void*>(&InternalCalls::LogWarning));
	mono_add_internal_call("Pitaya.Core.Log::Debug(string)", reinterpret_cast<const void*>(&InternalCalls::LogDebug));
	mono_add_internal_call("Pitaya.Core.Log::Error(string)", reinterpret_cast<const void*>(&InternalCalls::LogError));
	mono_add_internal_call("Pitaya.Entity::CheckEntity", reinterpret_cast<const void*>(&InternalCalls::CheckEntity));
	mono_add_internal_call("Pitaya.Entity::ReadName", reinterpret_cast<const void*>(&InternalCalls::ReadName));
	mono_add_internal_call("Pitaya.GameObject::WriteName", reinterpret_cast<const void*>(&InternalCalls::WriteName));
	mono_add_internal_call("Pitaya.GameObject::ReadActiveSelf", reinterpret_cast<const void*>(&InternalCalls::ReadActiveSelf));
	mono_add_internal_call("Pitaya.GameObject::ReadActiveInHierarchy", reinterpret_cast<const void*>(&InternalCalls::ReadActiveInHierarchy));
	mono_add_internal_call("Pitaya.GameObject::WriteActive", reinterpret_cast<const void*>(&InternalCalls::WriteActive));
	mono_add_internal_call("Pitaya.Transform::ReadLocalPosition", reinterpret_cast<const void*>(&InternalCalls::ReadLocalPosition));
	mono_add_internal_call("Pitaya.Transform::WriteLocalPosition", reinterpret_cast<const void*>(&InternalCalls::WriteLocalPosition));
	std::construct_at(&backendStorage.Cast<MonoVirtualMachineContext>(), MonoVirtualMachineContext{ virtualMachine });
	return true;
}
void Pitaya::Runtime::VirtualMachine::ReleaseVirtualMachineContext() noexcept
{
	auto& context = backendStorage.Cast<MonoVirtualMachineContext>();
	auto* virtualMachine = context.VirtualMachine;
	mono_jit_cleanup(virtualMachine->RootDomain);
	Pitaya::Core::Delete(virtualMachine);
	std::destroy_at(&context);
}
Pitaya::Runtime::ManagedMemoryStats Pitaya::Runtime::VirtualMachine::GetManagedMemoryStatsInContext() const noexcept
{
	if (!mono_get_root_domain())
		return {};

	// Query the live heap without triggering a collection or summing overlapping generations.
	return
	{
		static_cast<uint64_t>(mono_gc_get_used_size()),
		static_cast<uint64_t>(mono_gc_get_heap_size()),
		static_cast<uint64_t>(mono_gc_collection_count(mono_gc_max_generation()))
	};
}
bool Pitaya::Runtime::VirtualMachine::LoadProgramInContext(const std::filesystem::path& path)
{
	auto* virtualMachine = backendStorage.Cast<MonoVirtualMachineContext>().VirtualMachine;
	if (virtualMachine->ProgramDomain)
	{
		Pitaya::Log::Error("A script program is already loaded.");
		return false;
	}

	const auto programPath = Pitaya::Core::ToUTF8(path);
	char domainName[] = "PitayaGameDomain";
	virtualMachine->ProgramDomain = mono_domain_create_appdomain(domainName, nullptr);
	if (!virtualMachine->ProgramDomain)
	{
		Pitaya::Log::Error("Failed to create the Mono program domain.");
		return false;
	}

	if (!mono_domain_set(virtualMachine->ProgramDomain, false))
	{
		UnloadProgramInContext();
		Pitaya::Log::Error("Failed to activate the Mono program domain.");
		return false;
	}

	const auto corePath = Pitaya::Core::ToUTF8(Pitaya::IO::GetRoot(Pitaya::IO::Directory::Executable) / "Pitaya.ScriptCore.dll");
	auto* core = mono_domain_assembly_open(virtualMachine->ProgramDomain, corePath.c_str());
	if (!core)
	{
		UnloadProgramInContext();
		Pitaya::Log::Error("Failed to load script core: {}", corePath);
		return false;
	}

	auto* coreImage = mono_assembly_get_image(core);
	virtualMachine->SynchronizeInput = FindCoreMethod(coreImage, "Input", "Synchronize", false, { MONO_TYPE_I, MONO_TYPE_I4 });
	if (!virtualMachine->SynchronizeInput)
	{
		UnloadProgramInContext();
		Pitaya::Log::Error("Failed to load Pitaya.Input.Synchronize(IntPtr, int) from {}", corePath);
		return false;
	}

	virtualMachine->SynchronizeTime = FindCoreMethod(coreImage, "Time", "Synchronize", false, { MONO_TYPE_R4, MONO_TYPE_R4 });
	if (!virtualMachine->SynchronizeTime)
	{
		UnloadProgramInContext();
		Pitaya::Log::Error("Failed to load Pitaya.Time.Synchronize(float, float) from {}", corePath);
		return false;
	}

	virtualMachine->BindBehaviour = FindCoreMethod(coreImage, "Behaviour", "Bind", true, { MONO_TYPE_U8 });
	if (!virtualMachine->BindBehaviour)
	{
		UnloadProgramInContext();
		Pitaya::Log::Error("Failed to load Pitaya.Behaviour.Bind(ulong) from {}", corePath);
		return false;
	}

	auto* assembly = mono_domain_assembly_open(virtualMachine->ProgramDomain, programPath.c_str());
	virtualMachine->ProgramImage = assembly ? mono_assembly_get_image(assembly) : nullptr;
	if (!virtualMachine->ProgramImage)
	{
		UnloadProgramInContext();
		Pitaya::Log::Error("Failed to load script program: {}", programPath);
		return false;
	}

	return true;
}
void Pitaya::Runtime::VirtualMachine::UnloadProgramInContext() noexcept
{
	auto* virtualMachine = backendStorage.Cast<MonoVirtualMachineContext>().VirtualMachine;
	if (!virtualMachine->ProgramDomain)
		return;

	virtualMachine->ScriptTypes.clear();
	virtualMachine->BindBehaviour = nullptr;
	virtualMachine->SynchronizeInput = nullptr;
	virtualMachine->SynchronizeTime = nullptr;
	virtualMachine->ProgramImage = nullptr;
	mono_domain_set(virtualMachine->RootDomain, true);
	mono_domain_unload(virtualMachine->ProgramDomain);
	virtualMachine->ProgramDomain = nullptr;
}
bool Pitaya::Runtime::VirtualMachine::SynchronizeFrameInContext()
{
	auto* virtualMachine = backendStorage.Cast<MonoVirtualMachineContext>().VirtualMachine;

	const auto& states = Pitaya::Input::GetKeyStates();
	const auto* keys = states.data();
	auto count = static_cast<int32_t>(states.size());
	void* inputArguments[] = { &keys, &count };
	if (!InvokeManagedMethod(virtualMachine->SynchronizeInput, nullptr, inputArguments))
		return false;

	auto delta = Pitaya::Time::delta();
	auto fixedDelta = Pitaya::Time::fixedDelta();
	void* timeArguments[] = { &delta, &fixedDelta };
	return InvokeManagedMethod(virtualMachine->SynchronizeTime, nullptr, timeArguments);
}
void Pitaya::Runtime::VirtualMachine::ResolveScriptTypeInContext(ScriptType* type)
{
	eastl::string typeName(type->Name);
	auto* virtualMachine = backendStorage.Cast<MonoVirtualMachineContext>().VirtualMachine;
	auto* reflectedType = mono_reflection_type_from_name(typeName.data(), virtualMachine->ProgramImage);
	auto* scriptClass = reflectedType ? mono_class_from_mono_type(reflectedType) : nullptr;
	if (!scriptClass || mono_class_get_image(scriptClass) != virtualMachine->ProgramImage ||
		(mono_class_get_flags(scriptClass) & (MONO_TYPE_ATTR_ABSTRACT | MONO_TYPE_ATTR_INTERFACE)) ||
		mono_class_is_valuetype(scriptClass) || mono_class_is_delegate(scriptClass) || mono_class_get_rank(scriptClass) ||
		HasGenericParameters(virtualMachine->ProgramImage, mono_class_get_type_token(scriptClass)))
	{
		Pitaya::Log::Error("Script type {} must be a concrete class in the project assembly.", type->Name);
		return;
	}

	auto* constructor = FindInstanceMethod(scriptClass, ".ctor");
	if (!constructor)
	{
		Pitaya::Log::Error("Script type {} requires a parameterless constructor.", type->Name);
		return;
	}

	auto& monoType = virtualMachine->ScriptTypes.emplace_back();
	monoType.Class = scriptClass;
	monoType.Constructor = constructor;
	if (mono_class_is_subclass_of(scriptClass, mono_method_get_class(virtualMachine->BindBehaviour), false))
		monoType.Bind = virtualMachine->BindBehaviour;

	const auto cacheCallback = [&](ScriptCallback callback, eastl::string_view name)
	{
		if (auto* method = FindCallback(scriptClass, name))
		{
			const auto index = static_cast<uint8_t>(callback);
			monoType.Callbacks[index] = method;
			type->CallbackMask |= 1u << index;
		}
	};
	cacheCallback(ScriptCallback::Awake, "Awake");
	cacheCallback(ScriptCallback::OnEnable, "OnEnable");
	cacheCallback(ScriptCallback::Start, "Start");
	cacheCallback(ScriptCallback::BeginFrame, "BeginFrame");
	cacheCallback(ScriptCallback::FixedUpdate, "FixedUpdate");
	cacheCallback(ScriptCallback::Update, "Update");
	cacheCallback(ScriptCallback::LateUpdate, "LateUpdate");
	cacheCallback(ScriptCallback::EndFrame, "EndFrame");
	cacheCallback(ScriptCallback::OnDisable, "OnDisable");
	cacheCallback(ScriptCallback::OnDestroy, "OnDestroy");
	type->BackendIndex = static_cast<uint32_t>(virtualMachine->ScriptTypes.size() - 1);
}
uint32_t Pitaya::Runtime::VirtualMachine::CreateScriptInstanceInContext(const ScriptType* type, EntityHandle owner)
{
	auto* virtualMachine = backendStorage.Cast<MonoVirtualMachineContext>().VirtualMachine;
	const auto& monoType = virtualMachine->ScriptTypes[type->BackendIndex];
	auto* object = mono_object_new(virtualMachine->ProgramDomain, monoType.Class);
	if (!object)
	{
		Pitaya::Log::Error("Failed to allocate an instance of script type {}.", type->Name);
		return 0;
	}
	const uint32_t handle = mono_gchandle_new(object, false);
	if (!handle)
	{
		Pitaya::Log::Error("Failed to retain an instance of script type {}.", type->Name);
		return 0;
	}

	uint64_t entityId = (static_cast<uint64_t>(owner.SceneVersion) << 32) | entt::to_integral(owner.Entity);
	void* arguments[] = { &entityId };
	if (!InvokeManagedMethod(monoType.Constructor, mono_gchandle_get_target(handle)) ||
		(monoType.Bind && !InvokeManagedMethod(monoType.Bind, mono_gchandle_get_target(handle), arguments)))
	{
		mono_gchandle_free(handle);
		return 0;
	}
	return handle;
}
void Pitaya::Runtime::VirtualMachine::DestroyScriptInstanceInContext(uint32_t handle) noexcept
{
	mono_gchandle_free(handle);
}
bool Pitaya::Runtime::VirtualMachine::InvokeScriptInstanceInContext(const ScriptType* type, uint32_t handle, ScriptCallback callback)
{
	auto* virtualMachine = backendStorage.Cast<MonoVirtualMachineContext>().VirtualMachine;
	const auto& monoType = virtualMachine->ScriptTypes[type->BackendIndex];
	auto* method = monoType.Callbacks[static_cast<uint8_t>(callback)];
	auto* object = mono_gchandle_get_target(handle);
	if (!object)
		return false;

	return InvokeManagedMethod(method, object);
}
#endif

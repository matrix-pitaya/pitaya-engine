#include<Runtime/Frontend/VirtualMachine.h>
#include<Core/Utils/File.h>
#include<Log/Common/FuncTable.h>
#include<Time/Common/FuncTable.h>

#include<eastl/string.h>
#include<eastl/string_view.h>
#include<eastl/unordered_map.h>

#include<memory>

#if defined(PITAYA_RUNTIME_MONO)
#include<mono/jit/jit.h>
#include<mono/metadata/appdomain.h>
#include<mono/metadata/assembly.h>
#include<mono/metadata/attrdefs.h>
#include<mono/metadata/class.h>
#include<mono/metadata/loader.h>
#include<mono/metadata/metadata.h>
#include<mono/metadata/object.h>
#include<mono/metadata/reflection.h>
#include<mono/metadata/row-indexes.h>

namespace
{
	struct MonoScriptType
	{
		MonoMethod* Constructor = nullptr;
		MonoMethod* Awake = nullptr;
		MonoMethod* OnEnable = nullptr;
		MonoMethod* Start = nullptr;
		MonoMethod* BeginFrame = nullptr;
		MonoMethod* FixedUpdate = nullptr;
		MonoMethod* Update = nullptr;
		MonoMethod* LateUpdate = nullptr;
		MonoMethod* EndFrame = nullptr;
		MonoMethod* OnDisable = nullptr;
		MonoMethod* OnDestroy = nullptr;
	};
	struct MonoVirtualMachine
	{
		MonoDomain* RootDomain = nullptr;
		MonoDomain* ProgramDomain = nullptr;
		MonoImage* ProgramImage = nullptr;
		eastl::unordered_map<MonoClass*, MonoScriptType> ScriptTypes;
		eastl::unordered_map<uint32_t, const MonoScriptType*> ScriptInstances;
	};
	struct MonoVirtualMachineContext
	{
		MonoVirtualMachine* VirtualMachine = nullptr;
	};

	void LogInfo(MonoString* message) noexcept
	{
		if (!message)
			return;

		auto* text = mono_string_to_utf8(message);
		if (!text)
			return;

		Pitaya::Log::Info(text);
		mono_free(text);
	}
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
	bool InvokeManagedMethod(MonoMethod* method, MonoObject* object)
	{
		MonoObject* exception = nullptr;
		mono_runtime_invoke(method, object, nullptr, &exception);
		if (!exception) { return true; }

		Pitaya::Log::Error("Managed exception in {}.{}: {}", mono_class_get_name(mono_method_get_class(method)),
			mono_method_get_name(method), mono_class_get_name(mono_object_get_class(exception)));
		return false;
	}
}

bool Pitaya::Runtime::VirtualMachine::InitializeVirtualMachineContext()
{
	const auto monoDirectory = Pitaya::Core::GetExecutableDirectory() / "mono";
	const auto libraryDirectory = (monoDirectory / "lib").string();
	const auto configDirectory = (monoDirectory / "etc").string();
	const auto assemblyDirectory = (Pitaya::Core::GetWorkspace() / "lib").string();
	mono_set_dirs(libraryDirectory.c_str(), configDirectory.c_str());
	mono_set_assemblies_path(assemblyDirectory.c_str());

	auto* virtualMachine = Pitaya::Core::New<MonoVirtualMachine>();
	virtualMachine->RootDomain = mono_jit_init("PitayaScriptJIT");
	if (!virtualMachine->RootDomain)
	{
		Pitaya::Core::Delete(virtualMachine);
		Pitaya::Log::Error("Failed to initialize the Mono runtime.");
		return false;
	}

	mono_add_internal_call("Pitaya.Core.Log::Info(string)", reinterpret_cast<const void*>(&LogInfo));
	mono_add_internal_call("Pitaya.Time::GetDelta()", reinterpret_cast<const void*>(&Pitaya::Time::delta));
	mono_add_internal_call("Pitaya.Time::GetFixedDelta()", reinterpret_cast<const void*>(&Pitaya::Time::fixedDelta));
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
bool Pitaya::Runtime::VirtualMachine::LoadProgramInContext(const std::filesystem::path& path)
{
	auto* virtualMachine = backendStorage.Cast<MonoVirtualMachineContext>().VirtualMachine;
	if (virtualMachine->ProgramDomain)
	{
		Pitaya::Log::Error("A script program is already loaded.");
		return false;
	}

	const auto programPath = path.string();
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

	for (const auto& instance : virtualMachine->ScriptInstances)
		mono_gchandle_free(instance.first);

	virtualMachine->ScriptInstances.clear();
	virtualMachine->ScriptTypes.clear();
	virtualMachine->ProgramImage = nullptr;
	mono_domain_set(virtualMachine->RootDomain, true);
	mono_domain_unload(virtualMachine->ProgramDomain);
	virtualMachine->ProgramDomain = nullptr;
}
uint32_t Pitaya::Runtime::VirtualMachine::CreateScriptInstanceInContext(eastl::string_view className)
{
	auto* virtualMachine = backendStorage.Cast<MonoVirtualMachineContext>().VirtualMachine;
	if (!virtualMachine->ProgramImage || className.empty())
		return 0;

	eastl::string typeName(className);
	auto* reflectedType = mono_reflection_type_from_name(typeName.data(), virtualMachine->ProgramImage);
	auto* type = reflectedType ? mono_class_from_mono_type(reflectedType) : nullptr;
	if (!type || mono_class_get_image(type) != virtualMachine->ProgramImage ||
		(mono_class_get_flags(type) & (MONO_TYPE_ATTR_ABSTRACT | MONO_TYPE_ATTR_INTERFACE)) ||
		mono_class_is_valuetype(type) || mono_class_is_delegate(type) || mono_class_get_rank(type) ||
		HasGenericParameters(virtualMachine->ProgramImage, mono_class_get_type_token(type)))
	{
		Pitaya::Log::Error("Script type {} must be a concrete class in the project assembly.", className);
		return 0;
	}

	auto [entry, inserted] = virtualMachine->ScriptTypes.try_emplace(type);
	auto* scriptType = &entry->second;
	if (inserted)
	{
		scriptType->Constructor = FindInstanceMethod(type, ".ctor");
		scriptType->Awake = FindCallback(type, "Awake");
		scriptType->OnEnable = FindCallback(type, "OnEnable");
		scriptType->Start = FindCallback(type, "Start");
		scriptType->BeginFrame = FindCallback(type, "BeginFrame");
		scriptType->FixedUpdate = FindCallback(type, "FixedUpdate");
		scriptType->Update = FindCallback(type, "Update");
		scriptType->LateUpdate = FindCallback(type, "LateUpdate");
		scriptType->EndFrame = FindCallback(type, "EndFrame");
		scriptType->OnDisable = FindCallback(type, "OnDisable");
		scriptType->OnDestroy = FindCallback(type, "OnDestroy");
	}
	if (!scriptType->Constructor)
	{
		Pitaya::Log::Error("Script type {} requires a parameterless constructor.", className);
		return 0;
	}

	auto* object = mono_object_new(virtualMachine->ProgramDomain, type);
	if (!object)
	{
		Pitaya::Log::Error("Failed to allocate an instance of script type {}.", className);
		return 0;
	}
	const uint32_t handle = mono_gchandle_new(object, false);
	if (!handle)
	{
		Pitaya::Log::Error("Failed to retain an instance of script type {}.", className);
		return 0;
	}

	if (!InvokeManagedMethod(scriptType->Constructor, mono_gchandle_get_target(handle)))
	{
		mono_gchandle_free(handle);
		return 0;
	}
	try
	{
		virtualMachine->ScriptInstances.emplace(handle, scriptType);
	}
	catch (...)
	{
		mono_gchandle_free(handle);
		throw;
	}
	return handle;
}
void Pitaya::Runtime::VirtualMachine::DestroyScriptInstanceInContext(uint32_t handle) noexcept
{
	auto* virtualMachine = backendStorage.Cast<MonoVirtualMachineContext>().VirtualMachine;
	if (virtualMachine->ScriptInstances.erase(handle))
		mono_gchandle_free(handle);
}
bool Pitaya::Runtime::VirtualMachine::InvokeScriptInstanceInContext(uint32_t handle, Callback callback)
{
	auto* virtualMachine = backendStorage.Cast<MonoVirtualMachineContext>().VirtualMachine;
	const auto instance = virtualMachine->ScriptInstances.find(handle);
	if (instance == virtualMachine->ScriptInstances.end())
		return false;

	const auto* scriptType = instance->second;
	MonoMethod* method = nullptr;
	switch (callback)
	{
		case Callback::Awake:
			method = scriptType->Awake;
			break;

		case Callback::OnEnable:
			method = scriptType->OnEnable;
			break;

		case Callback::Start:
			method = scriptType->Start;
			break;

		case Callback::BeginFrame:
			method = scriptType->BeginFrame;
			break;

		case Callback::FixedUpdate:
			method = scriptType->FixedUpdate;
			break;

		case Callback::Update:
			method = scriptType->Update;
			break;

		case Callback::LateUpdate:
			method = scriptType->LateUpdate;
			break;

		case Callback::EndFrame:
			method = scriptType->EndFrame;
			break;

		case Callback::OnDisable:
			method = scriptType->OnDisable;
			break;

		case Callback::OnDestroy:
			method = scriptType->OnDestroy;
			break;
	}
	if (!method)
		return true;

	auto* object = mono_gchandle_get_target(handle);
	if (!object)
		return false;

	return InvokeManagedMethod(method, object);
}
#endif

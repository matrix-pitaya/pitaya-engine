#include<Runtime/SceneArchive.h>
#include<Asset/Common/AssetRef.h>
#include<Runtime/SceneComponents.h>
#include<Runtime/Component/Camera.h>
#include<Runtime/Component/MeshRenderer.h>
#include<Runtime/Component/MaterialOverride.h>

#include<cmath>
#include<cstring>
#include<stdexcept>

namespace
{
	// The runtime and editor both traverse the entity hierarchy recursively.
	constexpr uint32_t MaxHierarchyDepth = 256;

	template<typename T>
	T ReadField(const Pitaya::Serialize::DeserializeContext& context, const auto& key)
	{
		T value;
		if (!context.Read(key, value))
			throw std::runtime_error(std::string("Invalid scene field ") + key);

		if constexpr (std::is_same_v<T, float>)
		{
			if (!std::isfinite(value))
				throw std::runtime_error("Expected a finite scene parameter.");
		}
		if constexpr (std::is_same_v<T, glm::vec3> || std::is_same_v<T, glm::vec4>)
		{
			if (glm::any(glm::isnan(value)) || glm::any(glm::isinf(value)))
				throw std::runtime_error("Expected a finite scene vector.");
		}
		return value;
	}
	Pitaya::Core::GUID ReadGUID(const Pitaya::Serialize::DeserializeContext& context, const auto& key)
	{
		auto text = ReadField<eastl::string>(context, key);
		Pitaya::Core::ToLower(text);
		const Pitaya::Core::GUID id(text);
		if (id.ToString() != eastl::string_view(text))
			throw std::runtime_error("Invalid scene asset GUID.");
		return id;
	}
	template<typename T>
	Pitaya::Asset::AssetRef<T> ReadAsset(const Pitaya::Serialize::DeserializeContext& context, const auto& key)
	{
		const auto id = ReadGUID(context, key);
		if (!id) { return nullptr; }
		auto asset = Pitaya::Asset::LoadAsset<T>(id);
		if (!asset)
			throw std::runtime_error(std::string("Unregistered scene asset ").append(id.ToString<std::string_view>()));
		return asset;
	}
}

void Pitaya::Runtime::SceneArchive::Serialize(Pitaya::Serialize::SerializeContext& context) const
{
	context.Write("Version", 1u);
	const auto skyBox = scene->GetInfo().SkyBox.GetGUID();
	context.Write("SkyBox", skyBox.ToString().data());
	context.Write("AmbientColor", scene->GetInfo().AmbientColor);

	// Store parents by one-based file index. Zero denotes a root entity.
	auto& ecs = scene->GetECS();
	struct Record
	{
		entt::entity Entity;
		uint32_t Parent;
		uint32_t Depth;
	};
	eastl::vector<Record> records;
	const auto count = ecs.GetView<Metadata>().size();
	records.reserve(count);
	const auto append = [&](entt::entity entity, uint32_t parent)
	{
		const auto depth = parent ? records[parent - 1].Depth + 1 : 1;
		while (entity != entt::null)
		{
			const auto* link = ecs.GetComponent<ChildLink>(entity);
			if (!link || records.size() == count || depth > MaxHierarchyDepth)
				throw std::runtime_error("Invalid scene hierarchy.");
			records.push_back({ entity, parent, depth });
			entity = link->GetNextSibling();
		}
	};

	append(ecs.GetRootEntity(), 0);
	context.Write("EntityCount", static_cast<uint32_t>(count));
	for (uint32_t i = 0; i < records.size(); ++i)
	{
		const auto entity = records[i].Entity;
		auto& item = context.GetSubContext("Entities").GetSubContext(std::to_string(i + 1));
		item.Write("Parent", records[i].Parent);
		WriteEntity(item, ecs, entity);
		append(ecs.GetComponent<ChildLink>(entity)->GetFirstChild(), i + 1);
	}
	if (records.size() != count)
		throw std::runtime_error("Unreachable scene entity.");
}
void Pitaya::Runtime::SceneArchive::Deserialize(const Pitaya::Serialize::DeserializeContext& context)
{
	if (ReadField<uint32_t>(context, "Version") != 1)
		throw std::runtime_error("Unsupported scene version.");

	auto& info = scene->GetInfo();
	info.AmbientColor = ReadField<glm::vec3>(context, "AmbientColor");
	info.SkyBox = ReadAsset<Pitaya::Asset::SkyBox>(context, "SkyBox");

	const auto count = ReadField<uint32_t>(context, "EntityCount");
	if (!count && !context.HasSubContext("Entities")) { return; }
	const auto& entities = context.GetSubContext("Entities");
	if (count > entt::entt_traits<entt::entity>::entity_mask || entities.GetAllSubKeys().size() != count)
		throw std::runtime_error("Invalid scene entity count.");

	auto& ecs = scene->GetECS();
	struct Record
	{
		entt::entity Entity = entt::null;
		entt::entity LastChild = entt::null;
		uint32_t Depth = 0;
	};
	eastl::vector<Record> records(count + 1);
	for (uint32_t i = 1; i <= count; ++i)
	{
		const auto& item = entities.GetSubContext(std::to_string(i));
		const auto parent = ReadField<uint32_t>(item, "Parent");
		// Earlier parents exclude cycles. Bound the recursive hierarchy update as well.
		if (parent >= i || records[parent].Depth >= MaxHierarchyDepth)
			throw std::runtime_error("Invalid scene parent or excessive hierarchy depth.");

		const auto entity = ReadEntity(item, ecs);
		records[i].Entity = entity;
		records[i].Depth = records[parent].Depth + 1;
		if (parent)
		{
			ecs.SetRelationship(entity, records[parent].Entity, records[parent].LastChild, false);
			records[parent].LastChild = entity;
		}
	}
}
void Pitaya::Runtime::SceneArchive::WriteEntity(Pitaya::Serialize::SerializeContext& context, GameScene::ECS& ecs, entt::entity entity)
{
	const auto* metadata = ecs.GetComponent<Metadata>(entity);
	const auto* transform = ecs.GetComponent<Transform>(entity);
	if (!metadata || !transform)
		throw std::runtime_error("Scene entity lacks metadata or transform.");
	context.Write("Name", eastl::string(metadata->GetName()));
	context.Write("Active", metadata->IsActive());

	auto& local = context.GetSubContext("Transform");
	const auto rotation = transform->GetLocalRotation();
	local.Write("Position", transform->GetLocalPosition());
	local.Write("Rotation", glm::vec4(rotation.x, rotation.y, rotation.z, rotation.w));
	local.Write("Scale", transform->GetLocalScale());

	if (const auto* renderer = ecs.GetComponent<MeshRenderer>(entity))
	{
		auto& mesh = context.GetSubContext("MeshRenderer");
		const auto meshId = renderer->GetMesh().GetGUID();
		mesh.Write("Mesh", meshId.ToString().data());
		mesh.Write("LayerMask", static_cast<uint32_t>(renderer->GetLayerMask()));
		mesh.Write("CastShadows", renderer->GetEnableShadowCast());
		mesh.Write("ReceiveShadows", renderer->GetReceiveShadow());
	}
	if (auto* overrides = ecs.GetComponent<MaterialOverride>(entity))
	{
		auto& materials = context.GetSubContext("MaterialOverride");
		const auto& slots = overrides->GetOverrideMaterials();
		materials.Write("Count", static_cast<uint32_t>(slots.size()));
		for (size_t i = 0; i < slots.size(); ++i)
		{
			const auto materialId = slots[i].GetGUID();
			materials.Write(std::to_string(i), materialId.ToString().data());
		}
	}
	if (auto* camera = ecs.GetComponent<Camera>(entity))
		WriteCamera(context.GetSubContext("Camera"), *camera);

	SceneComponents::Write(context, ecs, entity);
}
entt::entity Pitaya::Runtime::SceneArchive::ReadEntity(const Pitaya::Serialize::DeserializeContext& context, GameScene::ECS& ecs)
{
	const auto name = ReadField<eastl::string>(context, "Name");
	const auto entity = ecs.CreateEntity(name);
	ecs.GetComponent<Metadata>(entity)->SetActive(ReadField<bool>(context, "Active"));

	const auto& local = context.GetSubContext("Transform");
	const auto rotation = ReadField<glm::vec4>(local, "Rotation");
	if (std::abs(glm::dot(rotation, rotation) - 1.0f) > 0.001f)
		throw std::runtime_error("Invalid scene quaternion.");
	ecs.GetComponent<Transform>(entity)->SetLocalTRS(ReadField<glm::vec3>(local, "Position"),
		glm::quat(rotation.w, rotation.x, rotation.y, rotation.z), ReadField<glm::vec3>(local, "Scale"));

	if (context.HasSubContext("MeshRenderer"))
	{
		const auto& mesh = context.GetSubContext("MeshRenderer");
		auto& renderer = ecs.AddComponent<MeshRenderer>(entity);
		if (const auto id = ReadGUID(mesh, "Mesh"))
		{
			renderer.LoadMesh(id);
			if (!renderer.GetMesh())
				throw std::runtime_error(std::string("Unregistered scene mesh ").append(id.ToString<std::string_view>()));
		}
		renderer.SetLayerMask(static_cast<Pitaya::Render::RenderLayer>(ReadField<uint32_t>(mesh, "LayerMask")));
		renderer.SetEnableShadowCast(ReadField<bool>(mesh, "CastShadows"));
		renderer.SetReceiveShadow(ReadField<bool>(mesh, "ReceiveShadows"));
	}
	if (context.HasSubContext("MaterialOverride"))
	{
		const auto& materials = context.GetSubContext("MaterialOverride");
		const auto count = ReadField<uint32_t>(materials, "Count");
		if (materials.GetAllSubKeys().size() != static_cast<size_t>(count) + 1)
			throw std::runtime_error("Invalid material override count.");
		auto& slots = ecs.AddComponent<MaterialOverride>(entity).GetOverrideMaterials();
		slots.reserve(count);
		for (uint32_t i = 0; i < count; ++i)
			slots.push_back(ReadAsset<Pitaya::Asset::Material>(materials, std::to_string(i)));
	}
	if (context.HasSubContext("Camera"))
		ReadCamera(context.GetSubContext("Camera"), ecs.AddComponent<Camera>(entity));
	if (!SceneComponents::Read(context, ecs, entity))
		throw std::runtime_error("Invalid scene component.");
	return entity;
}
void Pitaya::Runtime::SceneArchive::WriteCamera(Pitaya::Serialize::SerializeContext& context, Camera& camera)
{
	const auto state = camera.GetCameraState();
	context.Write("Type", static_cast<uint32_t>(state.Type));
	context.Write("FovDegrees", state.FovDegrees);
	context.Write("AspectRatio", state.AspectRatio);
	context.Write("OrthoSize", state.OrthoSize);
	context.Write("NearClip", state.NearClip);
	context.Write("FarClip", state.FarClip);
	context.Write("CullingMask", static_cast<uint32_t>(camera.GetCullingMask()));
	const auto renderTarget = camera.GetRenderTarget().GetGUID();
	context.Write("RenderTarget", renderTarget.ToString().data());

	const auto& post = camera.GetPostProcessSetting();
	if (post.Steps.size() > UINT32_MAX)
		throw std::runtime_error("Invalid camera effect count.");
	context.Write("EffectCount", static_cast<uint32_t>(post.Steps.size()));
	for (size_t i = 0; i < post.Steps.size(); ++i)
	{
		auto& effect = context.GetSubContext("Effect" + std::to_string(i));
		const auto& step = post.Steps[i];
		effect.Write("Type", static_cast<uint32_t>(step.Type));
		if (step.Type == Pitaya::Render::PostProcessType::GammaCorrection)
		{
			Pitaya::Render::GammaCorrectionParams params;
			std::memcpy(&params, step.ShaderParams.data(), sizeof(params));
			effect.Write("Gamma", params.Gamma);
		}
		else if (step.Type == Pitaya::Render::PostProcessType::Bloom)
		{
			Pitaya::Render::BloomParams params;
			std::memcpy(&params, step.ShaderParams.data(), sizeof(params));
			effect.Write("Threshold", params.Threshold);
			effect.Write("Intensity", params.Intensity);
		}
		else if (step.Type == Pitaya::Render::PostProcessType::ToneMapping)
		{
			Pitaya::Render::ToneMappingParams params;
			std::memcpy(&params, step.ShaderParams.data(), sizeof(params));
			effect.Write("Exposure", params.Exposure);
		}
		else if (step.Type != Pitaya::Render::PostProcessType::Bilt)
		{
			throw std::runtime_error("Unknown camera effect.");
		}
	}
}
void Pitaya::Runtime::SceneArchive::ReadCamera(const Pitaya::Serialize::DeserializeContext& context, Camera& camera)
{
	Pitaya::Core::CameraState state;
	const auto type = ReadField<uint32_t>(context, "Type");
	if (type > static_cast<uint32_t>(Pitaya::Core::CameraType::Orthographic))
		throw std::runtime_error("Unknown camera type.");
	state.Type = static_cast<Pitaya::Core::CameraType>(type);
	state.FovDegrees = ReadField<float>(context, "FovDegrees");
	state.AspectRatio = ReadField<float>(context, "AspectRatio");
	state.OrthoSize = ReadField<float>(context, "OrthoSize");
	state.NearClip = ReadField<float>(context, "NearClip");
	state.FarClip = ReadField<float>(context, "FarClip");
	if (state.AspectRatio <= 0 || state.FarClip <= state.NearClip ||
		(state.Type == Pitaya::Core::CameraType::Perspective && (state.NearClip <= 0 || state.FovDegrees <= 0 || state.FovDegrees >= 180)) ||
		(state.Type == Pitaya::Core::CameraType::Orthographic && state.OrthoSize <= 0))
		throw std::runtime_error("Invalid camera projection.");

	camera.SetCameraState(state);
	camera.SetCullingMask(static_cast<Pitaya::Render::RenderLayer>(ReadField<uint32_t>(context, "CullingMask")));
	if (const auto id = ReadGUID(context, "RenderTarget"))
	{
		camera.SetRenderTarget(id);
		if (!camera.GetRenderTarget())
			throw std::runtime_error(std::string("Unregistered scene render target ").append(id.ToString<std::string_view>()));
	}

	auto& post = camera.GetPostProcessSetting();
	const auto count = ReadField<uint32_t>(context, "EffectCount");
	// Verify the archive before reserving memory from an untrusted count.
	size_t effectCount = 0;
	for (const auto& key : context.GetAllSubKeys())
	{
		if (key != "EffectCount" && key.compare(0, 6, "Effect") == 0)
			++effectCount;
	}
	if (effectCount != count)
		throw std::runtime_error("Invalid camera effect count.");
	post.Clear();
	post.Steps.reserve(count);
	for (uint32_t i = 0; i < count; ++i)
	{
		const auto& effect = context.GetSubContext("Effect" + std::to_string(i));
		Pitaya::Render::PostProcessStep step;
		step.Type = static_cast<Pitaya::Render::PostProcessType>(ReadField<uint32_t>(effect, "Type"));
		if (step.Type == Pitaya::Render::PostProcessType::GammaCorrection)
			step.SetParams(Pitaya::Render::GammaCorrectionParams{ ReadField<float>(effect, "Gamma") });
		else if (step.Type == Pitaya::Render::PostProcessType::Bloom)
			step.SetParams(Pitaya::Render::BloomParams{ ReadField<float>(effect, "Threshold"), ReadField<float>(effect, "Intensity") });
		else if (step.Type == Pitaya::Render::PostProcessType::ToneMapping)
			step.SetParams(Pitaya::Render::ToneMappingParams{ ReadField<float>(effect, "Exposure") });
		else if (step.Type != Pitaya::Render::PostProcessType::Bilt)
			throw std::runtime_error("Unknown camera effect.");
		post.AddStep(step);
	}
}

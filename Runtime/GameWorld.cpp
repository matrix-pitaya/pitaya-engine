#include<Runtime/GameWorld.h>
#include<Runtime/GameScene.h>
#include<Runtime/SceneArchive.h>
#include<Runtime/Component/Camera.h>
#include<Runtime/Component/Parent.h>
#include<Runtime/Component/Light.h>

#include<IO/Common/FuncTable.h>
#include<Log/Common/FuncTable.h>

#include<eastl/finally.h>
#include<utility>

bool Pitaya::Runtime::GameWorld::Initialize()
{
	auto* scene = PITAYA_NEW(GameScene);
	if (!scene)
		return false;

	ReplaceActiveScene(scene);
	auto& ecs = activeScene->GetECS();
	ecs.ReserveDestroyQueue(1024);

	// Start with a minimal scene until a project scene is opened.
	entt::entity light = ecs.CreateEntity("Light");
	ecs.AddComponent<Light>(light);
	ecs.GetComponent<Transform>(light)->SetLocalEulerAngles(glm::radians(glm::vec3(-9.5f, 25.0f, 2.5f)));
	ecs.AddComponent<Camera>(ecs.CreateEntity("Main Camera"));

	return true;
}
void Pitaya::Runtime::GameWorld::Release()
{
	ReplaceActiveScene(nullptr);
}
bool Pitaya::Runtime::GameWorld::Startup()
{
	activeScene->GetInfo().SkyBox = Pitaya::Asset::LoadAsset<Pitaya::Asset::SkyBox>(Pitaya::Asset::SkyBox::Default);
	return true;
}
bool Pitaya::Runtime::GameWorld::SaveScene(const std::filesystem::path& path)
{
	if (!activeScene || path.filename().empty())
		return false;

	std::string data;
	try
	{
		if (!SceneArchive(activeScene).SerializeToString(data))
			return false;
	}
	catch (const std::exception& error)
	{
		Pitaya::Log::Error("Failed to serialize scene: {}", error.what());
		return false;
	}

	const auto target = Pitaya::IO::GetNativePath(path, Pitaya::IO::FileAccess::Write);
	if (target.empty() || (target.has_parent_path() && Pitaya::IO::CreateDirectories(target.parent_path()) != Pitaya::IO::FileResult::Success))
		return false;

	return Pitaya::IO::WriteText(target, data) == Pitaya::IO::FileResult::Success;
}
bool Pitaya::Runtime::GameWorld::LoadScene(const std::filesystem::path& path)
{
	if (!Pitaya::IO::IsFile(path)) { return false; }
	std::string data;
	if (Pitaya::IO::ReadText(path, data) != Pitaya::IO::FileResult::Success || data.empty()) { return false; }

	auto* scene = PITAYA_NEW(GameScene);
	auto discard = eastl::make_finally([scene] { PITAYA_DELETE(scene); });
	if (!SceneArchive(scene).DeserializeFromString(data)) { return false; }

	scene->GetECS().ReserveDestroyQueue(1024);
	scene->GetECS().ProcessHierarchySystem(Pitaya::Core::PassKey<GameWorld>());
	ReplaceActiveScene(scene);
	discard.dismiss();
	return true;
}
void Pitaya::Runtime::GameWorld::UpdateHierarchy(Pitaya::Core::PassKey<Pitaya::Engine::Engine>)
{
	if (activeScene)
		activeScene->GetECS().ProcessHierarchySystem(Pitaya::Core::PassKey<GameWorld>());
}
void Pitaya::Runtime::GameWorld::FlushDestroyQueue(Pitaya::Core::PassKey<Pitaya::Engine::Engine>)
{
	if (activeScene)
		activeScene->GetECS().ProcessDelayDestroyQueue(Pitaya::Core::PassKey<GameWorld>());
}
void Pitaya::Runtime::GameWorld::ReplaceActiveScene(GameScene* scene) noexcept
{
	if (activeScene == scene)
		return;

	auto* previous = std::exchange(activeScene, scene);
	++sceneVersion;
	PITAYA_DELETE(previous);
}

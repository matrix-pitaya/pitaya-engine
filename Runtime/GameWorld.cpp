#include<Runtime/GameWorld.h>
#include<Runtime/GameScene.h>
#include<Runtime/Component/Camera.h>
#include<Runtime/Component/Parent.h>
#include<Runtime/Component/Light.h>

#include<utility>

bool Pitaya::Runtime::GameWorld::Initialize()
{
	auto* scene = PITAYA_NEW(GameScene);
	if (!scene)
		return false;

	ReplaceActiveScene(scene);
	activeScene->GetInfo().SkyBox = Pitaya::Asset::LoadAsset<Pitaya::Asset::SkyBox>(Pitaya::Asset::SkyBox::Default);
	auto& ecs = activeScene->GetECS();
	ecs.ReserveDestroyQueue(1024);

	// TODO: Load the serialized scene.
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
void Pitaya::Runtime::GameWorld::ReplaceActiveScene(GameScene* scene) noexcept
{
	if (activeScene == scene)
		return;

	auto* previous = std::exchange(activeScene, scene);
	++sceneVersion;
	PITAYA_DELETE(previous);
}
void Pitaya::Runtime::GameWorld::LateUpdate()
{
	// invoke before render
	if (auto* _activeScene = GetActiveScene())
		_activeScene->GetECS().ProcessHierarchySystem(Pitaya::Core::PassKey<GameWorld>());
}
void Pitaya::Runtime::GameWorld::EndFrame()
{
	// delay destroy at the end of the frame
	if (auto* _activeScene = GetActiveScene())
		_activeScene->GetECS().ProcessDelayDestroyQueue(Pitaya::Core::PassKey<GameWorld>());
}

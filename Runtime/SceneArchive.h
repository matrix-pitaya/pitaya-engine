#pragma once

#include<Runtime/GameScene.h>
#include<Serialize/Serializable.h>

namespace Pitaya::Runtime
{
	struct Camera;

	class SceneArchive final : public Pitaya::Serialize::Serializable
	{
	public:
		explicit SceneArchive(GameScene* scene) noexcept
			: scene(scene) {}

	private:
		void Serialize(Pitaya::Serialize::SerializeContext& context) const override;
		void Deserialize(const Pitaya::Serialize::DeserializeContext& context) override;

	private:
		static void WriteEntity(Pitaya::Serialize::SerializeContext& context, GameScene::ECS& ecs, entt::entity entity);
		static entt::entity ReadEntity(const Pitaya::Serialize::DeserializeContext& context, GameScene::ECS& ecs);
		static void WriteCamera(Pitaya::Serialize::SerializeContext& context, Camera& camera);
		static void ReadCamera(const Pitaya::Serialize::DeserializeContext& context, Camera& camera);

	private:
		GameScene* scene;
	};
}

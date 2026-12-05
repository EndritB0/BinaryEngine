#include "pch.h"
#include "BinaryEngine/Scene/Scene.h"

#include "BinaryEngine/Asset/AssetManager.h"
#include "BinaryEngine/Physics/CharacterController.h"
#include "BinaryEngine/Physics/PhysicsBody.h"
#include "BinaryEngine/Physics/PhysicsWorld.h"
#include "BinaryEngine/Renderer/Font.h"
#include "BinaryEngine/Renderer/Renderer.h"
#include "BinaryEngine/Scene/Components.h"
#include "BinaryEngine/Scene/Entity.h"

namespace BinaryEngine {

	Scene::Scene() :
		Scene(SceneSpecification{})
	{}

	Scene::Scene(const SceneSpecification& specification) :
		m_PhysicsWorld(std::make_unique<PhysicsWorld>(PhysicsWorld::Passkey{}, *this, specification.Physics))
	{
		m_PhysicsWorld->Connect(m_Registry);
		CORE_INFO("[Scene] Scene Initialised");
	}

	Scene::~Scene()
	{
		CORE_INFO("[Scene] Scene Shutdown");
	}

	Entity Scene::CreateEntity(const std::string& name)
	{
		Entity entity{ m_Registry.create(), this };
		entity.AddComponent<TagComponent>(name.empty() ? "Entity" : name);
		entity.AddComponent<TransformComponent>();
		return entity;
	}

	void Scene::DestroyEntity(Entity entity)
	{
		const entt::entity entityHandle{ entity };
		if (!entity.IsValid() || entity != Entity{ entityHandle, this })
		{
			CORE_WARN("[Scene] Can't destroy {}: it was already destroyed, or it belongs to another scene", entityHandle);
			return;
		}

		m_Registry.destroy(entityHandle);
	}

	void Scene::OnFixedUpdate(TimeStep fixedStep)
	{
		m_PhysicsWorld->Step(m_Registry, fixedStep);
	}

	void Scene::OnUpdate(TimeStep dt, float interpolationAlpha)
	{
		const float seconds{ dt.GetSeconds() };

		auto animatedSpriteView = m_Registry.view<SpriteComponent, AnimationComponent>();
		animatedSpriteView.each([seconds](SpriteComponent& sprite, AnimationComponent& animation) {
			const AnimationClip* clip{ animation.CurrentClip };
			if (!clip || clip->Frames.empty() || !animation.Playing || animation.Finished)
			{
				return;
			}

			const std::size_t frameCount{ clip->Frames.size() };

			if (clip->FrameDuration > 0.0f)
			{
				animation.ElapsedTime += seconds;
				while (animation.ElapsedTime >= clip->FrameDuration)
				{
					animation.ElapsedTime -= clip->FrameDuration;

					if (animation.CurrentFrame + 1 < frameCount)
					{
						animation.CurrentFrame++;
					}
					else if (clip->Looping)
					{
						animation.CurrentFrame = 0;
					}
					else
					{
						animation.CurrentFrame = frameCount - 1;
						animation.Finished = true;
						break;
					}
				}
			}

			const std::size_t safeFrame{ std::clamp(animation.CurrentFrame, std::size_t{ 0 }, frameCount - 1) };
			sprite.Region = clip->Frames[safeFrame];
			sprite.UseRegion = true;
		});

		m_PhysicsWorld->Interpolate(m_Registry, interpolationAlpha);
	}

	void Scene::OnRender(Renderer& renderer, AssetManager& assetManager)
	{
		auto nineSliceView{ GetAllEntitiesWith<TransformComponent, NineSliceComponent>() };

		nineSliceView.each([&](auto& transform, auto& nineSlice) {
			if (!nineSlice.TextureHandle.IsValid())
			{
				return;
			}

			auto textureAsset{ assetManager.GetAsset<Texture2D>(nineSlice.TextureHandle) };

			if (!textureAsset)
			{
				return;
			}

			renderer.DrawNineSlice(*textureAsset, transform.transform, nineSlice.Region, nineSlice.Specification, nineSlice.Sprite);
		});

		auto spriteView{ GetAllEntitiesWith<TransformComponent, SpriteComponent>() };

		spriteView.each([&](auto& transform, auto& sprite) {
			if (!sprite.TextureHandle.IsValid())
			{
				return;
			}

			auto textureAsset = assetManager.GetAsset<Texture2D>(sprite.TextureHandle);

			if (!textureAsset)
			{
				return;
			}

			if (sprite.UseRegion)
			{
				renderer.DrawSprite(*textureAsset, transform.transform, sprite.Region, sprite.Specification);
			}
			else
			{
				renderer.DrawSprite(*textureAsset, transform.transform, sprite.Specification);
			}
		});

		auto textView{ GetAllEntitiesWith<TransformComponent, TextComponent>() };

		textView.each([&](auto& transform, auto& text) {
			if (!text.FontHandle.IsValid())
			{
				return;
			}

			auto fontAsset = assetManager.GetAsset<Font>(text.FontHandle);

			if (!fontAsset)
			{
				return;
			}

			renderer.DrawText(*fontAsset, text.Text, transform.transform, text.Specification);
		});
	}

	PhysicsWorld& Scene::GetPhysicsWorld()
	{
		return *m_PhysicsWorld;
	}

	const PhysicsWorld& Scene::GetPhysicsWorld() const
	{
		return *m_PhysicsWorld;
	}

	PhysicsBody Scene::GetPhysicsBody(Entity entity)
	{
		return m_PhysicsWorld->FindBody(m_Registry, entity);
	}

	CharacterController Scene::GetCharacterController(Entity entity)
	{
		return m_PhysicsWorld->FindCharacterController(m_Registry, entity);
	}

}

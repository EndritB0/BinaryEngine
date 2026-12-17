#include "pch.h"
#include "BinaryEngine/Scene/Scene.h"

#include "BinaryEngine/Asset/AssetManager.h"
#include "BinaryEngine/Physics/CharacterController.h"
#include "BinaryEngine/Physics/PhysicsBody.h"
#include "BinaryEngine/Physics/PhysicsWorld.h"
#include "BinaryEngine/Renderer/Font.h"
#include "BinaryEngine/Renderer/Renderer.h"
#include "BinaryEngine/Scene/Components.h"
#include "BinaryEngine/Scene/Detail/SceneHierarchy.h"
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

		Detail::DestroySubtree(m_Registry, entityHandle);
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
		Detail::PropagateTransforms(m_Registry);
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

	bool Scene::SetEntityParent(Entity child, Entity parent)
	{
		const entt::entity childHandle{ child };
		const entt::entity parentHandle{ parent };
		if (!child.IsValid() || child != Entity{ childHandle, this } || !parent.IsValid() || parent != Entity{ parentHandle, this })
		{
			CORE_WARN("[Scene] Can't parent {} to {}: one of them was destroyed, or belongs to another scene", childHandle, parentHandle);
			return false;
		}

		if (Detail::FindParent(m_Registry, childHandle) == parentHandle)
		{
			return true;
		}

		const TransformComponent* childTransform{ m_Registry.try_get<TransformComponent>(childHandle) };
		const TransformComponent* parentTransform{ m_Registry.try_get<TransformComponent>(parentHandle) };
		if (!childTransform || !parentTransform)
		{
			CORE_ERROR("[Scene] Can't parent {} to {}: both need a TransformComponent", childHandle, parentHandle);
			return false;
		}

		if (Detail::IsInSubtree(m_Registry, parentHandle, childHandle))
		{
			CORE_ERROR("[Scene] Can't parent {} to {}: the parent is the entity itself or one of its descendants", childHandle, parentHandle);
			return false;
		}

		if (m_Registry.any_of<RigidBodyComponent, CharacterControllerComponent>(childHandle))
		{
			CORE_ERROR("[Scene] Can't parent {}: it has a RigidBodyComponent or a CharacterControllerComponent, and physics bodies must be roots", childHandle);
			return false;
		}

		const Transform& parentWorldTransform{ parentTransform->transform };
		if (parentWorldTransform.Scale.x == 0.0f || parentWorldTransform.Scale.y == 0.0f)
		{
			CORE_ERROR("[Scene] Can't parent {} to {}: the parent's world scale ({}, {}) has a zero axis, so the child's local pose can't be computed", childHandle, parentHandle, parentWorldTransform.Scale.x, parentWorldTransform.Scale.y);
			return false;
		}

		Detail::UnlinkFromParent(m_Registry, childHandle);
		const Transform localTransform{ Detail::ComputeLocalTransform(childTransform->transform, parentWorldTransform) };
		Detail::LinkToParent(m_Registry, childHandle, parentHandle);
		m_Registry.emplace_or_replace<LocalTransformComponent>(childHandle, localTransform);
		return true;
	}

	void Scene::RemoveEntityParent(Entity child)
	{
		const entt::entity childHandle{ child };
		if (!child.IsValid() || child != Entity{ childHandle, this })
		{
			CORE_WARN("[Scene] Can't remove {}'s parent: it was destroyed, or it belongs to another scene", childHandle);
			return;
		}

		if (Detail::FindParent(m_Registry, childHandle) == entt::null)
		{
			CORE_WARN("[Scene] Can't remove {}'s parent: it has none", childHandle);
			return;
		}

		Detail::UnlinkFromParent(m_Registry, childHandle);
		m_Registry.remove<LocalTransformComponent>(childHandle);
	}

	Entity Scene::GetEntityParent(Entity child)
	{
		const entt::entity childHandle{ child };
		if (!child.IsValid() || child != Entity{ childHandle, this })
		{
			return Entity{};
		}

		const entt::entity parentHandle{ Detail::FindParent(m_Registry, childHandle) };
		return parentHandle == entt::null ? Entity{} : Entity{ parentHandle, this };
	}

}

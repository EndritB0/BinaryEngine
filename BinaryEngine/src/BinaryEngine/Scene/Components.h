#pragma once

#include <string>

#include "BinaryEngine/Asset/AssetTypes.h"
#include "BinaryEngine/Core/Transform.h"
#include "BinaryEngine/Physics/CharacterControllerTypes.h"
#include "BinaryEngine/Physics/PhysicsTypes.h"
#include "BinaryEngine/Renderer/AnimationClip.h"
#include "BinaryEngine/Renderer/NineSliceSpecification.h"
#include "BinaryEngine/Renderer/SpriteSpecification.h"
#include "BinaryEngine/Renderer/TextSpecification.h"
#include "BinaryEngine/Renderer/TextureRegion.h"

namespace BinaryEngine {

	struct TagComponent {
		std::string Tag;

		TagComponent() :
			Tag(std::string()) {}
		TagComponent(const std::string& tag) :
			Tag(tag) {}
	};

	struct TransformComponent {
		Transform transform{};

		TransformComponent() = default;
		TransformComponent(const TransformComponent&) = default;
		TransformComponent(const Transform& initialTransform) :
			transform(initialTransform) {}
	};

	struct LocalTransformComponent {
		BinaryEngine::Transform Transform{};

		LocalTransformComponent() = default;
		LocalTransformComponent(const LocalTransformComponent&) = default;
		LocalTransformComponent(const BinaryEngine::Transform& transform) :
			Transform(transform) {}
	};

	struct SpriteComponent {
		AssetHandle TextureHandle{};
		TextureRegion Region{};
		bool UseRegion{ false };
		SpriteSpecification Specification{};

		SpriteComponent() = default;
		SpriteComponent(const SpriteComponent&) = default;
		SpriteComponent(AssetHandle handle) :
			TextureHandle(handle) {}
		SpriteComponent(AssetHandle handle, const TextureRegion& region) :
			TextureHandle(handle), Region(region), UseRegion(true) {}
	};

	struct NineSliceComponent {
		AssetHandle TextureHandle{};
		TextureRegion Region{};
		NineSliceSpecification Specification{};
		SpriteSpecification Sprite{};

		NineSliceComponent() = default;
		NineSliceComponent(const NineSliceComponent&) = default;
		NineSliceComponent(AssetHandle textureHandle, const TextureRegion& region, const NineSliceSpecification& specification) :
			TextureHandle(textureHandle), Region(region), Specification(specification) {}
	};

	struct TextComponent {
		AssetHandle FontHandle{};
		std::string Text;
		TextSpecification Specification{};

		TextComponent() = default;
		TextComponent(const TextComponent&) = default;
		TextComponent(AssetHandle handle, const std::string& text) :
			FontHandle(handle), Text(text) {}
		TextComponent(AssetHandle handle, const std::string& text, const TextSpecification& specification) :
			FontHandle(handle), Text(text), Specification(specification) {}
	};

	struct AnimationComponent {
		const AnimationClip* CurrentClip{ nullptr };
		float ElapsedTime{ 0.0f };
		std::size_t CurrentFrame{ 0 };
		bool Playing{ true };
		bool Finished{ false };

		AnimationComponent() = default;
		AnimationComponent(const AnimationComponent&) = default;
		AnimationComponent(const AnimationClip* clip) :
			CurrentClip(clip) {}

		void Play(const AnimationClip* clip)
		{
			if (CurrentClip == clip)
			{
				return;
			}

			CurrentClip = clip;
			ElapsedTime = 0.0f;
			CurrentFrame = 0;
			Playing = true;
			Finished = false;
		}
	};

	struct RigidBodyComponent {
		RigidBodySpecification Specification{};

		RigidBodyComponent() = default;
		RigidBodyComponent(const RigidBodyComponent&) = default;
		RigidBodyComponent(const RigidBodySpecification& specification) :
			Specification(specification) {}
	};

	struct BoxColliderComponent {
		BoxColliderSpecification Specification{};

		BoxColliderComponent() = default;
		BoxColliderComponent(const BoxColliderComponent&) = default;
		BoxColliderComponent(const BoxColliderSpecification& specification) :
			Specification(specification) {}
	};

	struct CircleColliderComponent {
		CircleColliderSpecification Specification{};

		CircleColliderComponent() = default;
		CircleColliderComponent(const CircleColliderComponent&) = default;
		CircleColliderComponent(const CircleColliderSpecification& specification) :
			Specification(specification) {}
	};

	struct CapsuleColliderComponent {
		CapsuleColliderSpecification Specification{};

		CapsuleColliderComponent() = default;
		CapsuleColliderComponent(const CapsuleColliderComponent&) = default;
		CapsuleColliderComponent(const CapsuleColliderSpecification& specification) :
			Specification(specification) {}
	};

	struct CharacterControllerComponent {
		CharacterControllerSpecification Specification{};

		CharacterControllerComponent() = default;
		CharacterControllerComponent(const CharacterControllerComponent&) = default;
		CharacterControllerComponent(const CharacterControllerSpecification& specification) :
			Specification(specification) {}
	};

}

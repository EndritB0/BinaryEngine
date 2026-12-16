#pragma once

#include <entt/entt.hpp>

#include "BinaryEngine/Core/Transform.h"

namespace BinaryEngine::Detail {

	struct HierarchyLinks {
		entt::entity Parent{ entt::null };
		entt::entity FirstChild{ entt::null };
		entt::entity PreviousSibling{ entt::null };
		entt::entity NextSibling{ entt::null };
	};

	entt::entity FindParent(const entt::registry& registry, entt::entity entity);
	bool IsInSubtree(const entt::registry& registry, entt::entity entity, entt::entity subtreeRoot);
	Transform ComputeLocalTransform(const Transform& worldTransform, const Transform& parentWorldTransform);
	void LinkToParent(entt::registry& registry, entt::entity child, entt::entity parent);
	void UnlinkFromParent(entt::registry& registry, entt::entity child);
	void PropagateTransforms(entt::registry& registry);
	void DestroySubtree(entt::registry& registry, entt::entity subtreeRoot);

}
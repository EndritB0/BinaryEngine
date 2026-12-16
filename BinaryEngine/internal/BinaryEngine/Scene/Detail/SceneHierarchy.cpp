#include "pch.h"
#include "BinaryEngine/Scene/Detail/SceneHierarchy.h"

#include "BinaryEngine/Scene/Components.h"

namespace {

	BinaryEngine::Vector2f Rotate(BinaryEngine::Vector2f vector, float degrees)
	{
		const float radians{ glm::radians(degrees) };
		const float cosine{ std::cos(radians) };
		const float sine{ std::sin(radians) };
		return { vector.x * cosine - vector.y * sine, vector.x * sine + vector.y * cosine };
	}

	BinaryEngine::Transform CombineTransforms(const BinaryEngine::Transform& parentWorldTransform, const BinaryEngine::Transform& localTransform)
	{
		const BinaryEngine::Vector2f offset{ Rotate(parentWorldTransform.Scale * BinaryEngine::Vector2f{ localTransform.Position.x, localTransform.Position.y }, parentWorldTransform.Rotation) };
		return {
			.Position{ parentWorldTransform.Position.x + offset.x, parentWorldTransform.Position.y + offset.y, parentWorldTransform.Position.z + localTransform.Position.z },
			.Rotation{ parentWorldTransform.Rotation + localTransform.Rotation },
			.Scale{ parentWorldTransform.Scale * localTransform.Scale },
		};
	}

	void RemoveLinksIfUnused(entt::registry& registry, entt::entity entity)
	{
		const BinaryEngine::Detail::HierarchyLinks& links{ registry.get<BinaryEngine::Detail::HierarchyLinks>(entity) };
		if (links.Parent == entt::null && links.FirstChild == entt::null)
		{
			registry.erase<BinaryEngine::Detail::HierarchyLinks>(entity);
		}
	}

	entt::entity FindNextInSubtree(const entt::registry& registry, entt::entity entity, entt::entity subtreeRoot)
	{
		const BinaryEngine::Detail::HierarchyLinks& links{ registry.get<BinaryEngine::Detail::HierarchyLinks>(entity) };
		if (links.FirstChild != entt::null)
		{
			return links.FirstChild;
		}

		entt::entity current{ entity };
		while (current != subtreeRoot)
		{
			const BinaryEngine::Detail::HierarchyLinks& currentLinks{ registry.get<BinaryEngine::Detail::HierarchyLinks>(current) };
			if (currentLinks.NextSibling != entt::null)
			{
				return currentLinks.NextSibling;
			}

			current = currentLinks.Parent;
		}

		return entt::null;
	}

	void UpdateWorldTransform(entt::registry& registry, entt::entity child)
	{
		const entt::entity parent{ registry.get<BinaryEngine::Detail::HierarchyLinks>(child).Parent };
		const BinaryEngine::LocalTransformComponent* localTransform{ registry.try_get<BinaryEngine::LocalTransformComponent>(child) };
		BinaryEngine::TransformComponent* worldTransform{ registry.try_get<BinaryEngine::TransformComponent>(child) };
		const BinaryEngine::TransformComponent* parentWorldTransform{ registry.try_get<BinaryEngine::TransformComponent>(parent) };
		if (!localTransform || !worldTransform || !parentWorldTransform)
		{
			return;
		}

		worldTransform->transform = CombineTransforms(parentWorldTransform->transform, localTransform->Transform);
	}

}

namespace BinaryEngine::Detail {

	entt::entity FindParent(const entt::registry& registry, entt::entity entity)
	{
		const HierarchyLinks* links{ registry.try_get<HierarchyLinks>(entity) };
		return links ? links->Parent : entt::null;
	}

	bool IsInSubtree(const entt::registry& registry, entt::entity entity, entt::entity subtreeRoot)
	{
		for (entt::entity current{ entity }; current != entt::null; current = FindParent(registry, current))
		{
			if (current == subtreeRoot)
			{
				return true;
			}
		}

		return false;
	}

	Transform ComputeLocalTransform(const Transform& worldTransform, const Transform& parentWorldTransform)
	{
		const Vector2f worldOffset{ worldTransform.Position.x - parentWorldTransform.Position.x, worldTransform.Position.y - parentWorldTransform.Position.y };
		const Vector2f localOffset{ Rotate(worldOffset, -parentWorldTransform.Rotation) / parentWorldTransform.Scale };
		return {
			.Position{ localOffset.x, localOffset.y, worldTransform.Position.z - parentWorldTransform.Position.z },
			.Rotation{ worldTransform.Rotation - parentWorldTransform.Rotation },
			.Scale{ worldTransform.Scale / parentWorldTransform.Scale },
		};
	}

	void LinkToParent(entt::registry& registry, entt::entity child, entt::entity parent)
	{
		registry.get_or_emplace<HierarchyLinks>(child).Parent = parent;

		HierarchyLinks& parentLinks{ registry.get_or_emplace<HierarchyLinks>(parent) };
		if (parentLinks.FirstChild == entt::null)
		{
			parentLinks.FirstChild = child;
			return;
		}

		entt::entity lastChild{ parentLinks.FirstChild };
		while (registry.get<HierarchyLinks>(lastChild).NextSibling != entt::null)
		{
			lastChild = registry.get<HierarchyLinks>(lastChild).NextSibling;
		}

		registry.get<HierarchyLinks>(lastChild).NextSibling = child;
		registry.get<HierarchyLinks>(child).PreviousSibling = lastChild;
	}

	void UnlinkFromParent(entt::registry& registry, entt::entity child)
	{
		HierarchyLinks* childLinks{ registry.try_get<HierarchyLinks>(child) };
		if (!childLinks || childLinks->Parent == entt::null)
		{
			return;
		}

		const entt::entity parent{ childLinks->Parent };
		if (childLinks->PreviousSibling != entt::null)
		{
			registry.get<HierarchyLinks>(childLinks->PreviousSibling).NextSibling = childLinks->NextSibling;
		}
		else
		{
			registry.get<HierarchyLinks>(parent).FirstChild = childLinks->NextSibling;
		}

		if (childLinks->NextSibling != entt::null)
		{
			registry.get<HierarchyLinks>(childLinks->NextSibling).PreviousSibling = childLinks->PreviousSibling;
		}

		childLinks->Parent = entt::null;
		childLinks->PreviousSibling = entt::null;
		childLinks->NextSibling = entt::null;
		RemoveLinksIfUnused(registry, child);
		RemoveLinksIfUnused(registry, parent);
	}

	void PropagateTransforms(entt::registry& registry)
	{
		const auto linksView{ registry.view<const HierarchyLinks>() };
		for (const entt::entity root : linksView)
		{
			if (linksView.get<const HierarchyLinks>(root).Parent != entt::null)
			{
				continue;
			}

			for (entt::entity child{ FindNextInSubtree(registry, root, root) }; child != entt::null; child = FindNextInSubtree(registry, child, root))
			{
				UpdateWorldTransform(registry, child);
			}
		}
	}

	void DestroySubtree(entt::registry& registry, entt::entity subtreeRoot)
	{
		UnlinkFromParent(registry, subtreeRoot);
		if (!registry.all_of<HierarchyLinks>(subtreeRoot))
		{
			registry.destroy(subtreeRoot);
			return;
		}

		std::vector<entt::entity> subtree;
		for (entt::entity member{ subtreeRoot }; member != entt::null; member = FindNextInSubtree(registry, member, subtreeRoot))
		{
			subtree.push_back(member);
		}

		for (const entt::entity member : subtree | std::views::reverse)
		{
			registry.destroy(member);
		}
	}

}
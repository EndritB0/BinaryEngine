#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

#include <glm/glm.hpp>

#include "BinaryEngine/Core/Math.h"
#include "BinaryEngine/Renderer/CameraSpecification.h"
#include "BinaryEngine/Renderer/Detail/BatchRendererType.h"
#include "BinaryEngine/Renderer/RenderSpace.h"
#include "BinaryEngine/Renderer/RendererSpecification.h"

struct SDL_GPUTexture;

namespace BinaryEngine::Detail {

	struct RenderState;

	inline constexpr std::uint32_t s_AbsoluteMaxQuads{ 16000000 };

	inline constexpr std::uint32_t s_NoClip{ std::numeric_limits<std::uint32_t>::max() };

	struct ClipRectangle {
		Vector2i Position{ 0, 0 };
		Vector2i Size{ 0, 0 };

		bool IsEmpty() const { return Size.x <= 0 || Size.y <= 0; }
	};

	struct RenderQueueEntry {
		const RenderState* State{ nullptr };
		::SDL_GPUTexture* Texture{ nullptr };
		TextureFilter Filter{ TextureFilter::Nearest };
		std::uint32_t ClipIndex{ s_NoClip };
		std::uint32_t CommandIndex{ 0 };
		float SortZ{ 0.0f };
		BatchRendererType RendererType{ BatchRendererType::Sprite };
		RenderSpace Space{ RenderSpace::World };
	};

	struct RenderBatch {
		const RenderState* State{ nullptr };
		::SDL_GPUTexture* Texture{ nullptr };
		TextureFilter Filter{ TextureFilter::Nearest };
		std::uint32_t ClipIndex{ s_NoClip };
		BatchRendererType RendererType{ BatchRendererType::Sprite };
		std::uint32_t FirstItem{ 0 };
		std::uint32_t ItemCount{ 0 };
	};

	struct SceneRecord {
		glm::mat4 ViewProjectionMatrix{ 1.0f };
		glm::mat4 ScreenViewProjectionMatrix{ 1.0f };
		CameraViewport Viewport{};
		std::size_t FirstEntry{ 0 };
		std::size_t FirstBatch{ 0 };
		std::size_t WorldBatchCount{ 0 };
		std::size_t ScreenBatchCount{ 0 };
		std::uint32_t KeptEntryCount{ 0 };
	};

	class RenderQueue {
	public:
		void Initialise(std::uint32_t initialEntryCapacity, std::uint32_t maxEntryCount);
		void ResetFrame();

		void OpenScene(const glm::mat4& viewProjectionMatrix, const glm::mat4& screenViewProjectionMatrix, const CameraViewport& viewport, Vector2i targetSize, Vector2f screenViewSize);
		const SceneRecord& CloseScene();
		void DiscardOpenScene();
		bool IsSceneOpen() const { return m_SceneOpen; }
		void PushClipRectangle(Vector2f position, Vector2f size);
		void PopClipRectangle();
		const ClipRectangle& GetClip(std::uint32_t clipIndex) const { return m_Clips[clipIndex]; }

		bool IsClipEmpty() const
		{
			if (m_ClipStack.empty())
			{
				return false;
			}
			return m_Clips[m_ClipStack.back()].IsEmpty();
		}

		bool HasRoomForEntry()
		{
			if (m_Entries.size() - m_Scenes.back().FirstEntry < s_AbsoluteMaxQuads)
			{
				return true;
			}

			m_FrameDroppedEntryCount++;
			return false;
		}

		void AddEntry(const RenderState* state, ::SDL_GPUTexture* texture, TextureFilter filter, std::uint32_t commandIndex, float sortZ, BatchRendererType rendererType, RenderSpace space)
		{
			m_Entries.emplace_back(state, texture, filter, m_ClipStack.empty() ? s_NoClip : m_ClipStack.back(), commandIndex, sortZ, rendererType, space);
		}

		bool ConsumeDropWarning();
		std::uint32_t GetFrameDroppedEntryCount() const { return m_FrameDroppedEntryCount; }
		std::uint32_t GetKeptEntryCount() const { return m_KeptEntryCount; }
		const std::vector<std::uint32_t>& GetDrawOrder(std::size_t rendererIndex) const { return m_DrawOrders[rendererIndex]; }
		const std::vector<SceneRecord>& GetScenes() const { return m_Scenes; }
		const RenderBatch& GetBatch(std::size_t batchIndex) const { return m_Batches[batchIndex]; }

	private:
		void SortKeys();
		std::size_t AppendBatches(const SceneRecord& scene, std::uint32_t firstKeyIndex, std::uint32_t keyCount);
		ClipRectangle MapToPixels(Vector2f position, Vector2f size) const;
		void ClearClipStack();

	private:
		std::vector<RenderQueueEntry> m_Entries;
		std::vector<std::uint64_t> m_SortKeys;
		std::vector<std::uint64_t> m_SortScratch;
		std::array<std::vector<std::uint32_t>, s_BatchRendererCount> m_DrawOrders;
		std::vector<RenderBatch> m_Batches;
		std::vector<SceneRecord> m_Scenes;
		std::vector<ClipRectangle> m_Clips;
		std::vector<std::uint32_t> m_ClipStack;
		CameraViewport m_ClipViewport{};
		ClipRectangle m_ClipBounds{};
		Vector2f m_ScreenViewSize{ 0.0f, 0.0f };
		std::uint32_t m_MaxEntryCount{ 0 };
		std::uint32_t m_KeptEntryCount{ 0 };
		std::uint32_t m_FrameDroppedEntryCount{ 0 };
		bool m_SceneOpen{ false };
		bool m_DropWarned{ false };
	};

}

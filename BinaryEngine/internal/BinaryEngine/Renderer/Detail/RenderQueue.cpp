#include "pch.h"
#include "BinaryEngine/Renderer/Detail/RenderQueue.h"

namespace {

	constexpr std::uint64_t s_ScreenSpaceKeyBit{ std::uint64_t{ 1 } << 63 };
	constexpr std::uint64_t s_SortDigitBits{ 11 };
	constexpr std::uint64_t s_SortDigitCount{ 3 };
	constexpr std::size_t s_SortDigitBucketCount{ std::size_t{ 1 } << s_SortDigitBits };
	constexpr std::uint64_t s_SortDigitMask{ s_SortDigitBucketCount - 1 };
	constexpr std::uint32_t s_SortKeyIndexBits{ 31 };
	constexpr std::uint64_t s_SortKeyIndexMask{ (std::uint64_t{ 1 } << s_SortKeyIndexBits) - 1 };
	static_assert(s_SortKeyIndexBits + s_SortDigitBits * s_SortDigitCount == 64, "The sort digits must cover every key bit above the index bits");

	std::uint32_t ToOrderableBits(float value)
	{
		const float normalisedValue{ value == 0.0f ? 0.0f : value };
		const std::uint32_t bits{ std::bit_cast<std::uint32_t>(normalisedValue) };
		return (bits & 0x80000000u) != 0 ? ~bits : (bits | 0x80000000u);
	}

	std::uint64_t MakeSortKey(BinaryEngine::RenderSpace space, float sortZ, std::uint32_t sceneEntryIndex)
	{
		const std::uint64_t spaceBit{ space == BinaryEngine::RenderSpace::Screen ? s_ScreenSpaceKeyBit : 0 };
		return spaceBit | (static_cast<std::uint64_t>(ToOrderableBits(sortZ)) << s_SortKeyIndexBits) | sceneEntryIndex;
	}

	std::size_t GetSortDigit(std::uint64_t sortKey, std::uint32_t digitIndex)
	{
		return (sortKey >> (s_SortKeyIndexBits + digitIndex * s_SortDigitBits)) & s_SortDigitMask;
	}

	std::int32_t ToFirstPixel(float edge)
	{
		return static_cast<std::int32_t>(std::ceil(edge - 0.5f));
	}

	BinaryEngine::Detail::ClipRectangle IntersectClipRectangles(const BinaryEngine::Detail::ClipRectangle& clip, const BinaryEngine::Detail::ClipRectangle& bounds)
	{
		const std::int32_t left{ std::max(clip.Position.x, bounds.Position.x) };
		const std::int32_t top{ std::max(clip.Position.y, bounds.Position.y) };
		const std::int32_t right{ std::min(clip.Position.x + clip.Size.x, bounds.Position.x + bounds.Size.x) };
		const std::int32_t bottom{ std::min(clip.Position.y + clip.Size.y, bounds.Position.y + bounds.Size.y) };

		if (right <= left || bottom <= top)
		{
			return {};
		}

		return { { left, top }, { right - left, bottom - top } };
	}

}

namespace BinaryEngine::Detail {

	void RenderQueue::Initialise(std::uint32_t initialEntryCapacity, std::uint32_t maxEntryCount)
	{
		m_MaxEntryCount = maxEntryCount;

		m_Entries.reserve(initialEntryCapacity);
		m_SortKeys.reserve(initialEntryCapacity);
		m_SortScratch.reserve(initialEntryCapacity);
		for (std::vector<std::uint32_t>& drawOrder : m_DrawOrders)
		{
			drawOrder.reserve(initialEntryCapacity);
		}
		m_Batches.reserve(64);
		m_Scenes.reserve(4);
	}

	void RenderQueue::ResetFrame()
	{
		m_Entries.clear();
		for (std::vector<std::uint32_t>& drawOrder : m_DrawOrders)
		{
			drawOrder.clear();
		}
		m_Batches.clear();
		m_Scenes.clear();
		m_Clips.clear();
		m_ClipStack.clear();
		m_SceneOpen = false;
		m_KeptEntryCount = 0;

		if (m_FrameDroppedEntryCount == 0)
		{
			m_DropWarned = false;
		}
		m_FrameDroppedEntryCount = 0;
	}

	void RenderQueue::OpenScene(const glm::mat4& viewProjectionMatrix, const glm::mat4& screenViewProjectionMatrix, const CameraViewport& viewport, Vector2i targetSize, Vector2f screenViewSize)
	{
		SceneRecord& scene{ m_Scenes.emplace_back() };
		scene.ViewProjectionMatrix = viewProjectionMatrix;
		scene.ScreenViewProjectionMatrix = screenViewProjectionMatrix;
		scene.Viewport = viewport;
		scene.FirstEntry = m_Entries.size();
		const bool hasViewport{ viewport.Size.x > 0 && viewport.Size.y > 0 };
		m_ClipViewport = hasViewport ? viewport : CameraViewport{ { 0, 0 }, targetSize };
		m_ClipBounds = IntersectClipRectangles({ m_ClipViewport.Position, m_ClipViewport.Size }, { { 0, 0 }, targetSize });
		m_ScreenViewSize = screenViewSize;
		m_ClipStack.clear();
		m_SceneOpen = true;
	}

	const SceneRecord& RenderQueue::CloseScene()
	{
		ClearClipStack();
		m_SceneOpen = false;

		SceneRecord& scene{ m_Scenes.back() };
		const std::uint32_t sceneEntryCount{ static_cast<std::uint32_t>(m_Entries.size() - scene.FirstEntry) };

		m_SortKeys.clear();
		for (std::uint32_t sceneEntryIndex{ 0 }; sceneEntryIndex < sceneEntryCount; sceneEntryIndex++)
		{
			const RenderQueueEntry& entry{ m_Entries[scene.FirstEntry + sceneEntryIndex] };
			m_SortKeys.push_back(MakeSortKey(entry.Space, entry.SortZ, sceneEntryIndex));
		}
		SortKeys();

		const auto firstScreenKey{ std::partition_point(m_SortKeys.begin(), m_SortKeys.end(), [](std::uint64_t sortKey) { return (sortKey & s_ScreenSpaceKeyBit) == 0; }) };
		const std::uint32_t worldEntryCount{ static_cast<std::uint32_t>(firstScreenKey - m_SortKeys.begin()) };
		const std::uint32_t screenEntryCount{ sceneEntryCount - worldEntryCount };

		const std::uint32_t entryBudget{ m_MaxEntryCount - m_KeptEntryCount };
		const std::uint32_t keptScreenEntryCount{ std::min(screenEntryCount, entryBudget) };
		const std::uint32_t keptWorldEntryCount{ std::min(worldEntryCount, entryBudget - keptScreenEntryCount) };
		m_FrameDroppedEntryCount += sceneEntryCount - keptWorldEntryCount - keptScreenEntryCount;

		scene.FirstBatch = m_Batches.size();
		scene.WorldBatchCount = AppendBatches(scene, 0, keptWorldEntryCount);
		scene.ScreenBatchCount = AppendBatches(scene, worldEntryCount, keptScreenEntryCount);
		scene.KeptEntryCount = keptWorldEntryCount + keptScreenEntryCount;

		m_KeptEntryCount += scene.KeptEntryCount;
		return scene;
	}

	void RenderQueue::DiscardOpenScene()
	{
		ClearClipStack();
		m_Entries.resize(m_Scenes.back().FirstEntry);
		m_Scenes.pop_back();
		m_SceneOpen = false;
	}

	void RenderQueue::PushClipRectangle(Vector2f position, Vector2f size)
	{
		const ClipRectangle& parent{ m_ClipStack.empty() ? m_ClipBounds : m_Clips[m_ClipStack.back()] };
		const bool isMappable{ !parent.IsEmpty()
			&& std::isfinite(position.x) && std::isfinite(position.y) && std::isfinite(size.x) && std::isfinite(size.y)
			&& size.x > 0.0f && size.y > 0.0f
			&& m_ScreenViewSize.x > 0.0f && m_ScreenViewSize.y > 0.0f };
		const ClipRectangle& clip{ isMappable ? IntersectClipRectangles(MapToPixels(position, size), parent) : ClipRectangle{} };
		m_ClipStack.push_back(static_cast<std::uint32_t>(m_Clips.size()));
		m_Clips.push_back(clip);
	}

	void RenderQueue::PopClipRectangle()
	{
		CORE_ASSERT(!m_ClipStack.empty(), "PopClipRectangle with no clip pushed");

		if (!m_ClipStack.empty())
		{
			m_ClipStack.pop_back();
		}
	}

	ClipRectangle RenderQueue::MapToPixels(Vector2f position, Vector2f size) const
	{
		const Vector2f pixelsPerUnit{ Vector2f{ m_ClipViewport.Size } / m_ScreenViewSize };
		const Vector2f viewportPosition{ m_ClipViewport.Position };
		const Vector2f boundsStart{ m_ClipBounds.Position };
		const Vector2f boundsEnd{ m_ClipBounds.Position + m_ClipBounds.Size };

		const Vector2f start{ glm::clamp(viewportPosition + position * pixelsPerUnit, boundsStart, boundsEnd) };
		const Vector2f end{ glm::clamp(viewportPosition + (position + size) * pixelsPerUnit, boundsStart, boundsEnd) };

		const Vector2i firstPixel{ ToFirstPixel(start.x), ToFirstPixel(start.y) };
		const Vector2i endPixel{ ToFirstPixel(end.x), ToFirstPixel(end.y) };
		return { firstPixel, endPixel - firstPixel };
	}

	void RenderQueue::ClearClipStack()
	{
		CORE_ASSERT(m_ClipStack.empty(), "The scene ended with {} clips still pushed", m_ClipStack.size());
		m_ClipStack.clear();
	}

	bool RenderQueue::ConsumeDropWarning()
	{
		if (m_FrameDroppedEntryCount == 0 || m_DropWarned)
		{
			return false;
		}

		m_DropWarned = true;
		return true;
	}

	void RenderQueue::SortKeys()
	{
		const std::size_t keyCount{ m_SortKeys.size() };
		if (keyCount == 0)
		{
			return;
		}

		std::array<std::array<std::uint32_t, s_SortDigitBucketCount>, s_SortDigitCount> histograms{};
		for (const std::uint64_t sortKey : m_SortKeys)
		{
			for (std::uint32_t digitIndex{ 0 }; digitIndex < s_SortDigitCount; digitIndex++)
			{
				histograms[digitIndex][GetSortDigit(sortKey, digitIndex)]++;
			}
		}

		m_SortScratch.resize(keyCount);
		for (std::uint32_t digitIndex{ 0 }; digitIndex < s_SortDigitCount; digitIndex++)
		{
			std::array<std::uint32_t, s_SortDigitBucketCount>& histogram{ histograms[digitIndex] };
			if (histogram[GetSortDigit(m_SortKeys[0], digitIndex)] == keyCount)
			{
				continue;
			}

			std::exclusive_scan(histogram.begin(), histogram.end(), histogram.begin(), std::uint32_t{ 0 });
			for (const std::uint64_t sortKey : m_SortKeys)
			{
				m_SortScratch[histogram[GetSortDigit(sortKey, digitIndex)]++] = sortKey;
			}
			m_SortKeys.swap(m_SortScratch);
		}

		CORE_ASSERT(std::is_sorted(m_SortKeys.begin(), m_SortKeys.end()), "The radix sort left the keys out of order, or they weren't built in entry order");
	}

	std::size_t RenderQueue::AppendBatches(const SceneRecord& scene, std::uint32_t firstKeyIndex, std::uint32_t keyCount)
	{
		const std::size_t firstBatchIndex{ m_Batches.size() };

		for (std::uint32_t keyIndex{ firstKeyIndex }; keyIndex < firstKeyIndex + keyCount; keyIndex++)
		{
			const RenderQueueEntry& entry{ m_Entries[scene.FirstEntry + (m_SortKeys[keyIndex] & s_SortKeyIndexMask)] };
			std::vector<std::uint32_t>& drawOrder{ m_DrawOrders[static_cast<std::size_t>(entry.RendererType)] };

			CORE_ASSERT(m_Batches.size() == firstBatchIndex || m_Batches.back().Texture != entry.Texture || m_Batches.back().Filter == entry.Filter, "Consecutive queue entries share a texture but not its filter. A texture has exactly one filter");

			const bool startsNewBatch{ m_Batches.size() == firstBatchIndex
				|| m_Batches.back().RendererType != entry.RendererType
				|| m_Batches.back().State != entry.State
				|| m_Batches.back().Texture != entry.Texture
				|| m_Batches.back().ClipIndex != entry.ClipIndex };

			if (startsNewBatch)
			{
				m_Batches.emplace_back(entry.State, entry.Texture, entry.Filter, entry.ClipIndex, entry.RendererType, static_cast<std::uint32_t>(drawOrder.size()), 0);
			}

			drawOrder.push_back(entry.CommandIndex);
			m_Batches.back().ItemCount++;
		}

		return m_Batches.size() - firstBatchIndex;
	}

}

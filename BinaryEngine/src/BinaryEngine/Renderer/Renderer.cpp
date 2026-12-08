#include "pch.h"
#include "BinaryEngine/Renderer/Renderer.h"

#include "BinaryEngine/Core/Transform.h"
#include "BinaryEngine/Renderer/Detail/BatchRenderer.h"
#include "BinaryEngine/Renderer/Detail/BatchRendererType.h"
#include "BinaryEngine/Renderer/Detail/QuadIndexBuffer.h"
#include "BinaryEngine/Renderer/Detail/RenderQueue.h"
#include "BinaryEngine/Renderer/Detail/RenderState.h"
#include "BinaryEngine/Renderer/Detail/ShapeRenderer.h"
#include "BinaryEngine/Renderer/Detail/SpriteRenderer.h"
#include "BinaryEngine/Renderer/Font.h"
#include "BinaryEngine/Renderer/OrthographicCamera.h"
#include "BinaryEngine/Renderer/Shader.h"
#include "BinaryEngine/Renderer/TextLayout.h"
#include "BinaryEngine/Renderer/Texture2D.h"
#include "BinaryEngine/Renderer/TextureRegion.h"
#include "BinaryEngine/Window/Window.h"

namespace {

	constexpr glm::vec4 s_NdcCorners[4]{
		{ -1.0f, -1.0f, 0.0f, 1.0f },
		{ 1.0f, -1.0f, 0.0f, 1.0f },
		{ 1.0f, 1.0f, 0.0f, 1.0f },
		{ -1.0f, 1.0f, 0.0f, 1.0f },
	};

	constexpr std::size_t s_MaxNineSliceCopies{ 256 };

	struct CullBounds {
		float minX{ 0.0f };
		float minY{ 0.0f };
		float maxX{ 0.0f };
		float maxY{ 0.0f };
		bool valid{ false };
	};

	struct AffineTransform2D {
		BinaryEngine::Vector2f AxisX{ 1.0f, 0.0f };
		BinaryEngine::Vector2f AxisY{ 0.0f, 1.0f };
		BinaryEngine::Vector2f Translation{ 0.0f, 0.0f };
	};

	struct NineSliceSpan {
		float Start{ 0.0f };
		float Length{ 0.0f };
		float TexelStart{ 0.0f };
		float TexelLength{ 0.0f };
	};

	const char* RenderAPIToDriverName(BinaryEngine::RenderAPI api)
	{
		switch (api)
		{
			case BinaryEngine::RenderAPI::Default: return nullptr;
			case BinaryEngine::RenderAPI::Vulkan: return "vulkan";
			case BinaryEngine::RenderAPI::Direct3D12: return "direct3d12";
			case BinaryEngine::RenderAPI::Metal: return "metal";
			default: return nullptr;
		}
	}

	SDL_GPUPresentMode ConvertPresentMode(BinaryEngine::PresentMode mode)
	{
		switch (mode)
		{
			case BinaryEngine::PresentMode::VSync: return SDL_GPU_PRESENTMODE_VSYNC;
			case BinaryEngine::PresentMode::Immediate: return SDL_GPU_PRESENTMODE_IMMEDIATE;
			case BinaryEngine::PresentMode::Mailbox: return SDL_GPU_PRESENTMODE_MAILBOX;
			default: return SDL_GPU_PRESENTMODE_VSYNC;
		}
	}

	std::string_view PresentModeToString(BinaryEngine::PresentMode mode)
	{
		switch (mode)
		{
			case BinaryEngine::PresentMode::VSync: return "VSync";
			case BinaryEngine::PresentMode::Immediate: return "Immediate";
			case BinaryEngine::PresentMode::Mailbox: return "Mailbox";
			default: return "Unknown";
		}
	}

	void NormaliseSpriteCapacitySpecification(BinaryEngine::RendererSpecification& specification)
	{
		if (specification.MaxQuadCapacity > BinaryEngine::Detail::s_AbsoluteMaxQuads)
		{
			CORE_WARN("[Renderer] MaxQuadCapacity ({}) exceeds the absolute limit, clamping to {}", specification.MaxQuadCapacity, BinaryEngine::Detail::s_AbsoluteMaxQuads);
			specification.MaxQuadCapacity = BinaryEngine::Detail::s_AbsoluteMaxQuads;
		}

		if (specification.MaxQuadCapacity == 0)
		{
			CORE_WARN("[Renderer] MaxQuadCapacity is 0, clamping to 1");
			specification.MaxQuadCapacity = 1;
		}

		if (specification.InitialQuadCapacity == 0)
		{
			CORE_WARN("[Renderer] InitialQuadCapacity is 0, clamping to 1");
			specification.InitialQuadCapacity = 1;
		}

		if (specification.InitialQuadCapacity > specification.MaxQuadCapacity)
		{
			CORE_WARN("[Renderer] InitialQuadCapacity ({}) exceeds MaxQuadCapacity ({}), clamping", specification.InitialQuadCapacity, specification.MaxQuadCapacity);
			specification.InitialQuadCapacity = specification.MaxQuadCapacity;
		}
	}

	SDL_FColor ToFloatColor(const BinaryEngine::Color& color)
	{
		return {
			static_cast<float>(color.red) / 255.0f,
			static_cast<float>(color.green) / 255.0f,
			static_cast<float>(color.blue) / 255.0f,
			static_cast<float>(color.alpha) / 255.0f,
		};
	}

	AffineTransform2D ToAffineTransform2DFromMatrix(const BinaryEngine::Transform& transform)
	{
		const glm::mat4 modelMatrix{ transform.GetModelMatrix() };
		return {
			.AxisX{ modelMatrix[0].x, modelMatrix[0].y },
			.AxisY{ modelMatrix[1].x, modelMatrix[1].y },
			.Translation{ modelMatrix[3].x, modelMatrix[3].y },
		};
	}

	AffineTransform2D ToAffineTransform2D(const BinaryEngine::Transform& transform)
	{
		if (transform.Rotation.x != 0.0f || transform.Rotation.y != 0.0f)
		{
			return ToAffineTransform2DFromMatrix(transform);
		}

		const float rotationRadians{ glm::radians(transform.Rotation.z) };
		const float cosine{ std::cos(rotationRadians) };
		const float sine{ std::sin(rotationRadians) };
		return {
			.AxisX{ cosine * transform.Scale.x, sine * transform.Scale.x },
			.AxisY{ -sine * transform.Scale.y, cosine * transform.Scale.y },
			.Translation{ transform.Position.x, transform.Position.y },
		};
	}

	float CalculateShapeMargin(BinaryEngine::Vector2f viewSize, BinaryEngine::Vector2i pixelSize)
	{
		if (pixelSize.x <= 0 || pixelSize.y <= 0)
		{
			return 0.0f;
		}

		return std::max(viewSize.x / static_cast<float>(pixelSize.x), viewSize.y / static_cast<float>(pixelSize.y));
	}

	bool IsDrawableNineSlice(const BinaryEngine::Transform& transform, const BinaryEngine::TextureRegion& region, const BinaryEngine::NineSliceSpecification& specification)
	{
		const BinaryEngine::NineSliceBorders& borders{ specification.Borders };
		return region.Size.x > 0 && region.Size.y > 0
			&& std::isfinite(specification.Size.x) && std::isfinite(specification.Size.y)
			&& specification.Size.x > 0.0f && specification.Size.y > 0.0f
			&& transform.Scale.x != 0.0f && transform.Scale.y != 0.0f
			&& borders.Left >= 0 && borders.Right >= 0 && borders.Top >= 0 && borders.Bottom >= 0
			&& std::int64_t{ borders.Left } + borders.Right <= region.Size.x
			&& std::int64_t{ borders.Top } + borders.Bottom <= region.Size.y;
	}

	bool AppendNineSliceMiddle(std::vector<NineSliceSpan>& spans, const NineSliceSpan& middle, BinaryEngine::NineSliceFillMode fillMode)
	{
		if (fillMode == BinaryEngine::NineSliceFillMode::Stretch || middle.TexelLength <= 0.0f || middle.Length <= 0.0f)
		{
			spans.push_back(middle);
			return false;
		}

		const float exactCopies{ middle.Length / middle.TexelLength };
		const float neededCopies{ fillMode == BinaryEngine::NineSliceFillMode::Tile ? std::ceil(exactCopies) : std::max(1.0f, std::round(exactCopies)) };
		const bool tooManyCopies{ neededCopies > static_cast<float>(s_MaxNineSliceCopies) };

		if (fillMode == BinaryEngine::NineSliceFillMode::Tile && !tooManyCopies)
		{
			const std::size_t copyCount{ static_cast<std::size_t>(neededCopies) };
			for (std::size_t copyIndex{ 0 }; copyIndex < copyCount; copyIndex++)
			{
				const float copyOffset{ middle.TexelLength * static_cast<float>(copyIndex) };
				const float copyLength{ std::min(middle.TexelLength, middle.Length - copyOffset) };
				spans.emplace_back(middle.Start + copyOffset, copyLength, middle.TexelStart, copyLength);
			}
			return false;
		}

		const std::size_t copyCount{ tooManyCopies ? s_MaxNineSliceCopies : static_cast<std::size_t>(neededCopies) };
		const float copyLength{ middle.Length / static_cast<float>(copyCount) };
		for (std::size_t copyIndex{ 0 }; copyIndex < copyCount; copyIndex++)
		{
			spans.emplace_back(middle.Start + copyLength * static_cast<float>(copyIndex), copyLength, middle.TexelStart, middle.TexelLength);
		}

		return tooManyCopies;
	}

	bool LayoutNineSliceAxis(std::vector<NineSliceSpan>& spans, float drawnLength, std::int32_t startBorder, std::int32_t endBorder, std::int32_t regionLength, BinaryEngine::NineSliceFillMode fillMode)
	{
		const float startTexels{ static_cast<float>(startBorder) };
		const float endTexels{ static_cast<float>(endBorder) };
		const float middleTexels{ static_cast<float>(regionLength - startBorder - endBorder) };
		const float cornerTexels{ startTexels + endTexels };

		const bool cornersShrink{ drawnLength < cornerTexels };
		const float startLength{ cornersShrink ? drawnLength * startTexels / cornerTexels : startTexels };
		const float endLength{ cornersShrink ? drawnLength - startLength : endTexels };
		const float middleLength{ cornersShrink ? 0.0f : drawnLength - cornerTexels };

		spans.clear();
		spans.emplace_back(0.0f, startLength, 0.0f, startTexels);
		const bool tooManyCopies{ AppendNineSliceMiddle(spans, { startLength, middleLength, startTexels, middleTexels }, fillMode) };
		spans.emplace_back(startLength + middleLength, endLength, startTexels + middleTexels, endTexels);
		return tooManyCopies;
	}

}

namespace BinaryEngine {

	struct Renderer::RendererData {
		SDL_GPUDevice* m_Device{ nullptr };
		SDL_Window* m_Window{ nullptr };

		Detail::RenderQueue m_Queue;
		Detail::QuadIndexBuffer m_QuadIndexBuffer;
		Detail::SpriteRenderer m_SpriteRenderer{ m_QuadIndexBuffer };
		Detail::ShapeRenderer m_ShapeRenderer{ m_QuadIndexBuffer };
		std::array<Detail::BatchRenderer*, Detail::s_BatchRendererCount> m_Renderers{ &m_SpriteRenderer, &m_ShapeRenderer };

		TextLayoutResult m_TextLayout;
		std::vector<NineSliceSpan> m_NineSliceColumns;
		std::vector<NineSliceSpan> m_NineSliceRows;
		bool m_NineSliceCopyLimitWarned{ false };

		CullBounds m_CullBounds;
		float m_WorldShapeMargin{ 0.0f };
		float m_ScreenShapeMargin{ 0.0f };
		Statistics m_Statistics;

		SDL_GPUCommandBuffer* m_CommandBuffer{ nullptr };
		SDL_GPUTexture* m_SwapchainTexture{ nullptr };
		std::uint32_t m_SwapchainWidth{ 0 };
		std::uint32_t m_SwapchainHeight{ 0 };

		Vector2i m_ViewportPosition{ 0, 0 };
		Vector2i m_ViewportSize{ 0, 0 };
		bool m_HasCustomViewport{ false };

		Color m_ClearColor{ Color::Black };
		RendererSpecification m_Specification;

		void SubmitSprite(const Texture2D& texture, const Transform& transform, const Vector2f& quadSize, const Vector2f& uvMin, const Vector2f& uvMax, const SpriteSpecification& specification);
		void SubmitNineSlice(const Texture2D& texture, const Transform& transform, const TextureRegion& region, const NineSliceSpecification& nineSliceSpecification, const SpriteSpecification& specification);
		void SubmitShape(Detail::ShapeType shapeType, const Transform& transform, const ShapeSpecification& specification);
		void AddShape(Detail::ShapeType shapeType, Vector2f center, Vector2f edgeX, Vector2f edgeY, Vector2f halfSize, Color color, float outlineThickness, float sortZ, RenderSpace space);
		void ResetFrame();
		void SetSceneViewport(SDL_GPURenderPass* renderPass, const Detail::SceneRecord& scene);
		void SetScissor(SDL_GPURenderPass* renderPass, std::uint32_t clipIndex);
		void DrawBatches(SDL_GPURenderPass* renderPass, const glm::mat4& viewProjection, std::size_t firstBatch, std::size_t batchCount, const Detail::RenderState*& boundState, Detail::BatchRendererType& boundRendererType, std::uint32_t& boundClipIndex);
		void DrawFrame(bool drawItems);
		bool UploadFrame();
		void SubmitFrame();
		void InitialiseRenderers(const Renderer& renderer);
		void CalculateCullBounds(const glm::mat4& inverseViewProjection);
		bool IsSpriteCulled(const Transform& transform, const Vector2f& quadSize) const;
		TextureFilter ResolveTextureFilter(const Texture2D& texture) const;
	};

	Renderer::Renderer(const Window& window, const RendererSpecification& specification) :
		m_Data(std::make_unique<RendererData>())
	{
		m_Data->m_Specification = specification;
		m_Data->m_Window = window.GetNativeWindow();

		NormaliseSpriteCapacitySpecification(m_Data->m_Specification);
		m_Data->m_Statistics.maxQuads = m_Data->m_Specification.MaxQuadCapacity;

		constexpr SDL_GPUShaderFormat shaderFormats{ SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_MSL };
		const char* requestedDriver{ RenderAPIToDriverName(m_Data->m_Specification.RenderAPI) };
		const bool debugMode{ m_Data->m_Specification.ValidationMode == ValidationMode::Enabled };

		m_Data->m_Device = SDL_CreateGPUDevice(shaderFormats, debugMode, requestedDriver);

		if (!m_Data->m_Device)
		{
			CORE_ERROR("[Renderer] Failed to create GPU Device: {}", SDL_GetError());
			return;
		}

		if (!SDL_ClaimWindowForGPUDevice(m_Data->m_Device, m_Data->m_Window))
		{
			CORE_ERROR("[Renderer] Failed to claim window for GPU device: {}", SDL_GetError());
			SDL_DestroyGPUDevice(m_Data->m_Device);
			m_Data->m_Device = nullptr;
			return;
		}

		SetPresentMode(m_Data->m_Specification.PresentMode);

		CORE_INFO("[Renderer] Renderer Initialized with API: {}", SDL_GetGPUDeviceDriver(m_Data->m_Device));

		m_Data->InitialiseRenderers(*this);
	}

	Renderer::~Renderer()
	{
		if (m_Data->m_Device)
		{
			for (Detail::BatchRenderer* renderer : m_Data->m_Renderers)
			{
				renderer->Release(m_Data->m_Device);
			}

			m_Data->m_QuadIndexBuffer.Release(m_Data->m_Device);

			if (m_Data->m_Window)
			{
				SDL_ReleaseWindowFromGPUDevice(m_Data->m_Device, m_Data->m_Window);
			}

			SDL_DestroyGPUDevice(m_Data->m_Device);
			CORE_INFO("[Renderer] Renderer Shutdown");
		}
	}

	SDL_GPUDevice* Renderer::GetNativeDevice() const
	{
		return m_Data->m_Device;
	}

	bool Renderer::IsValid() const
	{
		if (!m_Data->m_Device || !m_Data->m_QuadIndexBuffer.IsValid())
		{
			return false;
		}

		return std::ranges::all_of(m_Data->m_Renderers, [](const Detail::BatchRenderer* renderer) { return renderer->IsValid(); });
	}

	Vector2i Renderer::GetViewportPosition() const
	{
		return m_Data->m_ViewportPosition;
	}

	Vector2i Renderer::GetViewportSize() const
	{
		return m_Data->m_ViewportSize;
	}

	bool Renderer::HasCustomViewport() const
	{
		return m_Data->m_HasCustomViewport;
	}

	PresentMode Renderer::GetPresentMode() const
	{
		return m_Data->m_Specification.PresentMode;
	}

	const Renderer::Statistics& Renderer::GetStatistics() const
	{
		return m_Data->m_Statistics;
	}

	void Renderer::SetViewport(Vector2i position, Vector2i size)
	{
		m_Data->m_ViewportPosition = position;
		m_Data->m_ViewportSize = size;
		m_Data->m_HasCustomViewport = true;
	}

	void Renderer::ResetViewport()
	{
		m_Data->m_ViewportPosition = { 0, 0 };
		m_Data->m_ViewportSize = { 0, 0 };
		m_Data->m_HasCustomViewport = false;
	}

	void Renderer::SetPresentMode(PresentMode mode)
	{
		SDL_GPUPresentMode sdlMode{ ConvertPresentMode(mode) };

		if (mode != PresentMode::VSync && !SDL_WindowSupportsGPUPresentMode(m_Data->m_Device, m_Data->m_Window, sdlMode))
		{
			CORE_WARN("[Renderer] Requested present mode '{}' is not supported by the window, falling back to VSync", PresentModeToString(mode));
			sdlMode = SDL_GPU_PRESENTMODE_VSYNC;
			mode = PresentMode::VSync;
		}

		if (!SDL_SetGPUSwapchainParameters(m_Data->m_Device, m_Data->m_Window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, sdlMode))
		{
			CORE_ERROR("[Renderer] Failed to set GPU Swapchain Parameters: {}", SDL_GetError());
			return;
		}

		m_Data->m_Specification.PresentMode = mode;
		CORE_TRACE("[Renderer] Present mode set to '{}'", PresentModeToString(mode));
	}

	void Renderer::Clear()
	{
		m_Data->ResetFrame();
		m_Data->m_SwapchainTexture = nullptr;

		m_Data->m_CommandBuffer = SDL_AcquireGPUCommandBuffer(m_Data->m_Device);
		if (!m_Data->m_CommandBuffer)
		{
			CORE_ERROR("[Renderer] Failed to acquire GPU command buffer: {}", SDL_GetError());
			return;
		}

		if (!SDL_WaitAndAcquireGPUSwapchainTexture(m_Data->m_CommandBuffer, m_Data->m_Window, &m_Data->m_SwapchainTexture, &m_Data->m_SwapchainWidth, &m_Data->m_SwapchainHeight))
		{
			CORE_ERROR("[Renderer] Failed to acquire swapchain texture: {}", SDL_GetError());
			m_Data->m_SwapchainTexture = nullptr;
		}
	}

	void Renderer::Present()
	{
		if (!m_Data->m_CommandBuffer)
		{
			return;
		}

		if (m_Data->m_SwapchainTexture)
		{
			m_Data->SubmitFrame();
		}

		if (!SDL_SubmitGPUCommandBuffer(m_Data->m_CommandBuffer))
		{
			CORE_ERROR("[Renderer] Failed to submit command buffer: {}", SDL_GetError());
		}

		m_Data->m_CommandBuffer = nullptr;
		m_Data->m_SwapchainTexture = nullptr;
	}

	void Renderer::SetClearColor(const Color& color)
	{
		m_Data->m_ClearColor = color;
	}

	void Renderer::BeginScene(OrthographicCamera& camera)
	{
		if (m_Data->m_Queue.IsSceneOpen())
		{
			m_Data->m_Queue.DiscardOpenScene();
		}

		const Vector2i swapchainSize{ static_cast<int>(m_Data->m_SwapchainWidth), static_cast<int>(m_Data->m_SwapchainHeight) };
		if (swapchainSize.x > 0 && swapchainSize.y > 0 && camera.GetWindowSize() != swapchainSize)
		{
			camera.OnResize(swapchainSize);
		}

		const Vector2f screenViewSize{ camera.GetScreenViewSize() };
		const CameraViewport viewport{ m_Data->m_HasCustomViewport ? CameraViewport{ m_Data->m_ViewportPosition, m_Data->m_ViewportSize } : camera.CalculateViewport(swapchainSize) };
		m_Data->m_Queue.OpenScene(camera.GetViewProjectionMatrix(), glm::ortho(0.0f, screenViewSize.x, screenViewSize.y, 0.0f, -1.0f, 1.0f), viewport, swapchainSize, screenViewSize);

		const Vector2i marginPixelSize{ viewport.Size.x > 0 && viewport.Size.y > 0 ? viewport.Size : swapchainSize };
		m_Data->m_WorldShapeMargin = CalculateShapeMargin(camera.GetWorldViewSize(), marginPixelSize);
		m_Data->m_ScreenShapeMargin = CalculateShapeMargin(screenViewSize, marginPixelSize);

		m_Data->m_Statistics.quadCount = 0;
		m_Data->m_Statistics.drawCalls = 0;
		m_Data->m_Statistics.culledSprites = 0;
		m_Data->m_Statistics.glyphCount = 0;

		m_Data->CalculateCullBounds(camera.GetInverseViewProjectionMatrix());
	}

	void Renderer::EndScene()
	{
		if (!m_Data->m_Queue.IsSceneOpen())
		{
			return;
		}

		if (!m_Data->m_CommandBuffer || !m_Data->m_SwapchainTexture)
		{
			m_Data->m_Queue.DiscardOpenScene();
			return;
		}

		const Detail::SceneRecord& scene{ m_Data->m_Queue.CloseScene() };
		m_Data->m_Statistics.quadCount = scene.KeptEntryCount;
		m_Data->m_Statistics.drawCalls = static_cast<std::uint32_t>(scene.WorldBatchCount + scene.ScreenBatchCount);
	}

	void Renderer::PushClipRectangle(Vector2f position, Vector2f size)
	{
		if (!m_Data->m_Queue.IsSceneOpen())
		{
			return;
		}

		m_Data->m_Queue.PushClipRectangle(position, size);
	}

	void Renderer::PopClipRectangle()
	{
		if (!m_Data->m_Queue.IsSceneOpen())
		{
			return;
		}

		m_Data->m_Queue.PopClipRectangle();
	}

	void Renderer::DrawSprite(const Texture2D& texture, const Transform& transform, const SpriteSpecification& specification)
	{
		Vector2f textureSize{ texture.GetSize() };
		m_Data->SubmitSprite(texture, transform, textureSize, { 0.0f, 0.0f }, { 1.0f, 1.0f }, specification);
	}

	void Renderer::DrawSprite(const Texture2D& texture, const Transform& transform, const TextureRegion& region, const SpriteSpecification& specification)
	{
		if (region.Size.x <= 0 || region.Size.y <= 0)
		{
			return;
		}

		Vector2f textureSize{ texture.GetSize() };
		if (textureSize.x <= 0.0f || textureSize.y <= 0.0f)
		{
			return;
		}

		Vector2f regionPosition{ region.Position };
		Vector2f regionSize{ region.Size };

		Vector2f uvMin{ regionPosition.x / textureSize.x, regionPosition.y / textureSize.y };
		Vector2f uvMax{ (regionPosition.x + regionSize.x) / textureSize.x, (regionPosition.y + regionSize.y) / textureSize.y };

		m_Data->SubmitSprite(texture, transform, regionSize, uvMin, uvMax, specification);
	}

	void Renderer::DrawNineSlice(const Texture2D& texture, const Transform& transform, const TextureRegion& region, const NineSliceSpecification& nineSliceSpecification, const SpriteSpecification& specification)
	{
		m_Data->SubmitNineSlice(texture, transform, region, nineSliceSpecification, specification);
	}

	void Renderer::DrawText(const Font& font, std::string_view text, const Transform& transform, const TextSpecification& specification)
	{
		if (!m_Data->m_Queue.IsSceneOpen() || m_Data->m_Queue.IsClipEmpty() || !font.IsValid())
		{
			return;
		}

		SDL_GPUTexture* nativeTexture{ font.GetTexture().GetNativeTexture() };
		if (!nativeTexture)
		{
			return;
		}

		LayoutText(font, text, specification, m_Data->m_TextLayout);
		if (m_Data->m_TextLayout.Glyphs.empty())
		{
			return;
		}

		const TextureFilter filter{ m_Data->ResolveTextureFilter(font.GetTexture()) };
		const float glyphScale{ specification.Size / font.GetPixelSize() };

		const float verticalSign{ specification.Space == RenderSpace::World ? -1.0f : 1.0f };

		const AffineTransform2D basis{ ToAffineTransform2D(transform) };

		for (const LaidOutGlyph& glyph : m_Data->m_TextLayout.Glyphs)
		{
			if (!m_Data->m_Queue.HasRoomForEntry())
			{
				return;
			}

			const float left{ glyph.Position.x * glyphScale };
			const float right{ (glyph.Position.x + glyph.Size.x) * glyphScale };
			const float top{ glyph.Position.y * glyphScale * verticalSign };
			const float bottom{ (glyph.Position.y + glyph.Size.y) * glyphScale * verticalSign };

			const std::uint32_t commandIndex{ m_Data->m_SpriteRenderer.AddCommand(basis.Translation + basis.AxisX * left + basis.AxisY * top, basis.AxisX * (right - left), basis.AxisY * (bottom - top), glyph.UVMin, glyph.UVMax, specification.FillColor) };
			m_Data->m_Queue.AddEntry(m_Data->m_SpriteRenderer.GetRenderState(), nativeTexture, filter, commandIndex, transform.Position.z, Detail::BatchRendererType::Sprite, specification.Space);

			m_Data->m_Statistics.glyphCount++;
		}
	}

	Vector2f Renderer::MeasureText(const Font& font, std::string_view text, const TextSpecification& specification) const
	{
		if (!font.IsValid())
		{
			return { 0.0f, 0.0f };
		}

		LayoutText(font, text, specification, m_Data->m_TextLayout);

		return m_Data->m_TextLayout.Bounds * (specification.Size / font.GetPixelSize());
	}

	void Renderer::DrawRectangle(const Transform& transform, const ShapeSpecification& specification)
	{
		m_Data->SubmitShape(Detail::ShapeType::Rectangle, transform, specification);
	}

	void Renderer::DrawCircle(const Transform& transform, const ShapeSpecification& specification)
	{
		m_Data->SubmitShape(Detail::ShapeType::Circle, transform, specification);
	}

	void Renderer::DrawTriangle(const Transform& transform, const ShapeSpecification& specification)
	{
		m_Data->SubmitShape(Detail::ShapeType::Triangle, transform, specification);
	}

	void Renderer::DrawLine(Vector2f start, Vector2f end, const LineSpecification& specification)
	{
		if (!m_Data->m_Queue.IsSceneOpen() || specification.Thickness <= 0.0f)
		{
			return;
		}

		const Vector2f lineVector{ end - start };
		const float lineLength{ glm::length(lineVector) };
		if (lineLength == 0.0f)
		{
			return;
		}

		const Vector2f direction{ lineVector / lineLength };
		const Vector2f edgeY{ Vector2f{ -direction.y, direction.x } * specification.Thickness };
		const Vector2f halfSize{ lineLength * 0.5f, specification.Thickness * 0.5f };

		m_Data->AddShape(Detail::ShapeType::Rectangle, (start + end) * 0.5f, lineVector, edgeY, halfSize, specification.Color, 0.0f, specification.SortZ, specification.Space);
	}

	void Renderer::RendererData::SubmitSprite(const Texture2D& texture, const Transform& transform, const Vector2f& quadSize, const Vector2f& uvMin, const Vector2f& uvMax, const SpriteSpecification& specification)
	{
		if (!m_Queue.IsSceneOpen() || m_Queue.IsClipEmpty())
		{
			return;
		}

		SDL_GPUTexture* nativeTexture{ texture.GetNativeTexture() };
		if (!nativeTexture)
		{
			return;
		}

		if (specification.Space == RenderSpace::World && m_Specification.CullSprites && m_CullBounds.valid && IsSpriteCulled(transform, quadSize))
		{
			m_Statistics.culledSprites++;
			return;
		}

		if (!m_Queue.HasRoomForEntry())
		{
			return;
		}

		const AffineTransform2D basis{ ToAffineTransform2D(transform) };
		const Vector2f axisY{ specification.Space == RenderSpace::Screen ? -basis.AxisY : basis.AxisY };

		const Vector2f edgeX{ basis.AxisX * quadSize.x };
		const Vector2f edgeY{ axisY * quadSize.y };

		std::uint32_t commandIndex{};
		Detail::SpriteCommand& command{ m_SpriteRenderer.EmplaceCommand(commandIndex) };
		command.Origin.x = basis.Translation.x - (edgeX.x + edgeY.x) * 0.5f;
		command.Origin.y = basis.Translation.y - (edgeX.y + edgeY.y) * 0.5f;
		command.EdgeX.x = edgeX.x;
		command.EdgeX.y = edgeX.y;
		command.EdgeY.x = edgeY.x;
		command.EdgeY.y = edgeY.y;
		command.UVStart.x = uvMin.x;
		command.UVStart.y = uvMax.y;
		command.UVEnd.x = uvMax.x;
		command.UVEnd.y = uvMin.y;
		command.VertexColor = specification.Tint;
		m_Queue.AddEntry(m_SpriteRenderer.GetRenderState(), nativeTexture, ResolveTextureFilter(texture), commandIndex, transform.Position.z, Detail::BatchRendererType::Sprite, specification.Space);
	}

	void Renderer::RendererData::SubmitNineSlice(const Texture2D& texture, const Transform& transform, const TextureRegion& region, const NineSliceSpecification& nineSliceSpecification, const SpriteSpecification& specification)
	{
		if (!m_Queue.IsSceneOpen() || m_Queue.IsClipEmpty())
		{
			return;
		}

		SDL_GPUTexture* nativeTexture{ texture.GetNativeTexture() };
		const Vector2f textureSize{ texture.GetSize() };
		if (!nativeTexture || textureSize.x <= 0.0f || textureSize.y <= 0.0f || !IsDrawableNineSlice(transform, region, nineSliceSpecification))
		{
			return;
		}

		const Vector2f size{ nineSliceSpecification.Size };
		if (specification.Space == RenderSpace::World && m_Specification.CullSprites && m_CullBounds.valid && IsSpriteCulled(transform, size))
		{
			m_Statistics.culledSprites++;
			return;
		}

		const NineSliceBorders& borders{ nineSliceSpecification.Borders };
		const bool columnsLimited{ LayoutNineSliceAxis(m_NineSliceColumns, size.x, borders.Left, borders.Right, region.Size.x, nineSliceSpecification.HorizontalFill) };
		const bool rowsLimited{ LayoutNineSliceAxis(m_NineSliceRows, size.y, borders.Top, borders.Bottom, region.Size.y, nineSliceSpecification.VerticalFill) };

		if ((columnsLimited || rowsLimited) && !m_NineSliceCopyLimitWarned)
		{
			m_NineSliceCopyLimitWarned = true;
			CORE_WARN("[Renderer] A 9-slice needed more than {} copies on one axis, so it's drawn with {} stretched copies instead. Further cases aren't logged.", s_MaxNineSliceCopies, s_MaxNineSliceCopies);
		}

		const AffineTransform2D basis{ ToAffineTransform2D(transform) };
		const Vector2f axisY{ specification.Space == RenderSpace::Screen ? -basis.AxisY : basis.AxisY };
		const Vector2f regionPosition{ region.Position };
		const TextureFilter filter{ ResolveTextureFilter(texture) };

		for (const NineSliceSpan& row : m_NineSliceRows)
		{
			for (const NineSliceSpan& column : m_NineSliceColumns)
			{
				if (row.Length <= 0.0f || column.Length <= 0.0f)
				{
					continue;
				}

				if (!m_Queue.HasRoomForEntry())
				{
					return;
				}

				const float left{ column.Start - size.x * 0.5f };
				const float bottom{ size.y * 0.5f - row.Start - row.Length };
				const Vector2f uvStart{ (regionPosition.x + column.TexelStart) / textureSize.x, (regionPosition.y + row.TexelStart + row.TexelLength) / textureSize.y };
				const Vector2f uvEnd{ (regionPosition.x + column.TexelStart + column.TexelLength) / textureSize.x, (regionPosition.y + row.TexelStart) / textureSize.y };

				const std::uint32_t commandIndex{ m_SpriteRenderer.AddCommand(basis.Translation + basis.AxisX * left + axisY * bottom, basis.AxisX * column.Length, axisY * row.Length, uvStart, uvEnd, specification.Tint) };
				m_Queue.AddEntry(m_SpriteRenderer.GetRenderState(), nativeTexture, filter, commandIndex, transform.Position.z, Detail::BatchRendererType::Sprite, specification.Space);
			}
		}
	}

	void Renderer::RendererData::SubmitShape(Detail::ShapeType shapeType, const Transform& transform, const ShapeSpecification& specification)
	{
		if (!m_Queue.IsSceneOpen() || transform.Scale.x == 0.0f || transform.Scale.y == 0.0f)
		{
			return;
		}

		const AffineTransform2D basis{ ToAffineTransform2D(transform) };
		const Vector2f edgeY{ specification.Space == RenderSpace::Screen ? -basis.AxisY : basis.AxisY };
		const Vector2f halfSize{ std::abs(transform.Scale.x) * 0.5f, std::abs(transform.Scale.y) * 0.5f };

		AddShape(shapeType, basis.Translation, basis.AxisX, edgeY, halfSize, specification.Color, specification.OutlineThickness, transform.Position.z, specification.Space);
	}

	void Renderer::RendererData::AddShape(Detail::ShapeType shapeType, Vector2f center, Vector2f edgeX, Vector2f edgeY, Vector2f halfSize, Color color, float outlineThickness, float sortZ, RenderSpace space)
	{
		if (m_Queue.IsClipEmpty() || !m_Queue.HasRoomForEntry())
		{
			return;
		}

		const float margin{ space == RenderSpace::Screen ? m_ScreenShapeMargin : m_WorldShapeMargin };

		const std::uint32_t commandIndex{ m_ShapeRenderer.AddCommand(shapeType, center, edgeX, edgeY, halfSize, margin, color, outlineThickness) };
		m_Queue.AddEntry(m_ShapeRenderer.GetRenderState(), nullptr, TextureFilter::Nearest, commandIndex, sortZ, Detail::BatchRendererType::Shape, space);
	}

	void Renderer::RendererData::ResetFrame()
	{
		m_Queue.ResetFrame();
		m_QuadIndexBuffer.ResetFrame();

		for (Detail::BatchRenderer* renderer : m_Renderers)
		{
			renderer->ResetFrame();
		}
	}

	void Renderer::RendererData::SetSceneViewport(SDL_GPURenderPass* renderPass, const Detail::SceneRecord& scene)
	{
		const bool useSceneViewport{ scene.Viewport.Size.x > 0 && scene.Viewport.Size.y > 0 };

		SDL_GPUViewport viewport{
			useSceneViewport ? static_cast<float>(scene.Viewport.Position.x) : 0.0f,
			useSceneViewport ? static_cast<float>(scene.Viewport.Position.y) : 0.0f,
			useSceneViewport ? static_cast<float>(scene.Viewport.Size.x) : static_cast<float>(m_SwapchainWidth),
			useSceneViewport ? static_cast<float>(scene.Viewport.Size.y) : static_cast<float>(m_SwapchainHeight),
			0.0f, 1.0f
		};
		SDL_SetGPUViewport(renderPass, &viewport);
	}

	void Renderer::RendererData::SetScissor(SDL_GPURenderPass* renderPass, std::uint32_t clipIndex)
	{
		SDL_Rect scissor{ 0, 0, static_cast<int>(m_SwapchainWidth), static_cast<int>(m_SwapchainHeight) };

		if (clipIndex != Detail::s_NoClip)
		{
			const Detail::ClipRectangle& clip{ m_Queue.GetClip(clipIndex) };
			scissor = { clip.Position.x, clip.Position.y, clip.Size.x, clip.Size.y };
		}

		SDL_SetGPUScissor(renderPass, &scissor);
	}

	void Renderer::RendererData::DrawBatches(SDL_GPURenderPass* renderPass, const glm::mat4& viewProjection, std::size_t firstBatch, std::size_t batchCount, const Detail::RenderState*& boundState, Detail::BatchRendererType& boundRendererType, std::uint32_t& boundClipIndex)
	{
		if (batchCount == 0)
		{
			return;
		}

		SDL_PushGPUVertexUniformData(m_CommandBuffer, 0, &viewProjection, static_cast<std::uint32_t>(sizeof(viewProjection)));

		for (std::size_t batchIndex{ firstBatch }; batchIndex < firstBatch + batchCount; batchIndex++)
		{
			const Detail::RenderBatch& batch{ m_Queue.GetBatch(batchIndex) };

			if (batch.State != boundState)
			{
				SDL_BindGPUGraphicsPipeline(renderPass, batch.State->Pipeline);
				boundState = batch.State;
			}

			Detail::BatchRenderer& renderer{ *m_Renderers[static_cast<std::size_t>(batch.RendererType)] };
			if (batch.RendererType != boundRendererType)
			{
				renderer.Bind(renderPass);
				boundRendererType = batch.RendererType;
			}

			if (batch.ClipIndex != boundClipIndex)
			{
				SetScissor(renderPass, batch.ClipIndex);
				boundClipIndex = batch.ClipIndex;
			}

			renderer.DrawBatch(renderPass, batch);
		}
	}

	void Renderer::RendererData::DrawFrame(bool drawItems)
	{
		SDL_GPUColorTargetInfo colorTarget{
			.texture{ m_SwapchainTexture },
			.clear_color{ ToFloatColor(m_ClearColor) },
			.load_op{ SDL_GPU_LOADOP_CLEAR },
			.store_op{ SDL_GPU_STOREOP_STORE },
		};

		SDL_GPURenderPass* renderPass{ SDL_BeginGPURenderPass(m_CommandBuffer, &colorTarget, 1, nullptr) };
		if (!renderPass)
		{
			return;
		}

		if (drawItems)
		{
			const Detail::RenderState* boundState{ nullptr };
			Detail::BatchRendererType boundRendererType{ Detail::BatchRendererType::Count };
			std::uint32_t boundClipIndex{ Detail::s_NoClip };

			for (const Detail::SceneRecord& scene : m_Queue.GetScenes())
			{
				SetSceneViewport(renderPass, scene);
				DrawBatches(renderPass, scene.ViewProjectionMatrix, scene.FirstBatch, scene.WorldBatchCount, boundState, boundRendererType, boundClipIndex);
				DrawBatches(renderPass, scene.ScreenViewProjectionMatrix, scene.FirstBatch + scene.WorldBatchCount, scene.ScreenBatchCount, boundState, boundRendererType, boundClipIndex);
			}
		}

		SDL_EndGPURenderPass(renderPass);
	}

	bool Renderer::RendererData::UploadFrame()
	{
		SDL_GPUCopyPass* copyPass{ SDL_BeginGPUCopyPass(m_CommandBuffer) };
		if (!copyPass)
		{
			CORE_ERROR("[Renderer] Failed to begin copy pass: {}", SDL_GetError());
			return false;
		}

		for (Detail::BatchRenderer* renderer : m_Renderers)
		{
			renderer->Upload(m_Device, copyPass);
		}

		SDL_EndGPUCopyPass(copyPass);
		return true;
	}

	void Renderer::RendererData::SubmitFrame()
	{
		if (m_Queue.ConsumeDropWarning())
		{
			CORE_WARN("[Renderer] The frame went over the quad limit of {} and dropped {} quads. Further drops aren't logged until a frame fits.", m_Specification.MaxQuadCapacity, m_Queue.GetFrameDroppedEntryCount());
		}

		for (std::size_t rendererIndex{ 0 }; rendererIndex < Detail::s_BatchRendererCount; rendererIndex++)
		{
			m_Renderers[rendererIndex]->PrepareFrame(m_Device, m_Queue.GetDrawOrder(rendererIndex));
		}

		m_Statistics.quadCapacity = m_QuadIndexBuffer.GetCapacity();

		const bool hasItems{ m_Queue.GetKeptEntryCount() > 0 };
		DrawFrame(hasItems && UploadFrame());
	}

	void Renderer::RendererData::InitialiseRenderers(const Renderer& renderer)
	{
		Shader spriteVertexShader;
		spriteVertexShader.Load("./resources/shader/sprite/sprite.vert", renderer, { ShaderStage::Vertex, 0, 1 });

		Shader spriteFragmentShader;
		spriteFragmentShader.Load("./resources/shader/sprite/sprite.frag", renderer, { ShaderStage::Fragment, 1, 0 });

		if (!spriteVertexShader.IsValid() || !spriteFragmentShader.IsValid())
		{
			CORE_ERROR("[Renderer] Failed to initialize sprite renderer");
			return;
		}

		if (!m_QuadIndexBuffer.Initialise(m_Device, m_Specification.InitialQuadCapacity, m_Specification.MaxQuadCapacity))
		{
			return;
		}

		m_Statistics.quadCapacity = m_QuadIndexBuffer.GetCapacity();

		if (!m_SpriteRenderer.Initialise(m_Device, m_Window, spriteVertexShader.GetNativeShader(), spriteFragmentShader.GetNativeShader(), m_Specification))
		{
			return;
		}

		Shader shapeVertexShader;
		shapeVertexShader.Load("./resources/shader/shape/shape.vert", renderer, { ShaderStage::Vertex, 0, 1 });

		Shader shapeFragmentShader;
		shapeFragmentShader.Load("./resources/shader/shape/shape.frag", renderer, { ShaderStage::Fragment, 0, 0 });

		if (!shapeVertexShader.IsValid() || !shapeFragmentShader.IsValid())
		{
			CORE_ERROR("[Renderer] Failed to initialize shape renderer");
			return;
		}

		if (!m_ShapeRenderer.Initialise(m_Device, m_Window, shapeVertexShader.GetNativeShader(), shapeFragmentShader.GetNativeShader(), m_Specification))
		{
			return;
		}

		m_Queue.Initialise(m_Specification.InitialQuadCapacity, m_Specification.MaxQuadCapacity);
		CORE_INFO("[Renderer] Renderers Initialised ({} quad capacity, {} max)", m_QuadIndexBuffer.GetCapacity(), m_Specification.MaxQuadCapacity);
	}

	void Renderer::RendererData::CalculateCullBounds(const glm::mat4& inverseViewProjection)
	{
		glm::vec4 firstCorner{ inverseViewProjection * s_NdcCorners[0] };
		firstCorner /= firstCorner.w;

		float minX{ firstCorner.x };
		float minY{ firstCorner.y };
		float maxX{ firstCorner.x };
		float maxY{ firstCorner.y };

		for (int cornerIndex{ 1 }; cornerIndex < 4; cornerIndex++)
		{
			glm::vec4 worldCorner{ inverseViewProjection * s_NdcCorners[cornerIndex] };
			worldCorner /= worldCorner.w;

			minX = std::min(minX, worldCorner.x);
			minY = std::min(minY, worldCorner.y);
			maxX = std::max(maxX, worldCorner.x);
			maxY = std::max(maxY, worldCorner.y);
		}

		m_CullBounds.valid = std::isfinite(minX)
			&& std::isfinite(maxX)
			&& std::isfinite(minY)
			&& std::isfinite(maxY)
			&& minX <= maxX && minY <= maxY;

		m_CullBounds.minX = minX;
		m_CullBounds.maxX = maxX;
		m_CullBounds.minY = minY;
		m_CullBounds.maxY = maxY;
	}

	bool Renderer::RendererData::IsSpriteCulled(const Transform& transform, const Vector2f& quadSize) const
	{
		const float halfWidth{ quadSize.x * transform.Scale.x * 0.5f };
		const float halfHeight{ quadSize.y * transform.Scale.y * 0.5f };
		const float radius{ std::sqrt(halfWidth * halfWidth + halfHeight * halfHeight) };

		return transform.Position.x + radius < m_CullBounds.minX
			|| transform.Position.x - radius > m_CullBounds.maxX
			|| transform.Position.y + radius < m_CullBounds.minY
			|| transform.Position.y - radius > m_CullBounds.maxY;
	}

	TextureFilter Renderer::RendererData::ResolveTextureFilter(const Texture2D& texture) const
	{
		return texture.m_Filter.value_or(m_Specification.TextureFilter);
	}

}

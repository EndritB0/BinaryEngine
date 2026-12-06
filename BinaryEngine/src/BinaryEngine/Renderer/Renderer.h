#pragma once

#include <cstdint>
#include <memory>
#include <string_view>

#include "BinaryEngine/Core/Color.h"
#include "BinaryEngine/Core/Math.h"
#include "BinaryEngine/Renderer/NineSliceSpecification.h"
#include "BinaryEngine/Renderer/RendererSpecification.h"
#include "BinaryEngine/Renderer/ShapeSpecification.h"
#include "BinaryEngine/Renderer/SpriteSpecification.h"
#include "BinaryEngine/Renderer/TextSpecification.h"

struct SDL_GPUDevice;

namespace BinaryEngine {

	class Font;
	class OrthographicCamera;
	class Texture2D;
	class Window;
	struct TextureRegion;
	struct Transform;

	class Renderer {
	public:
		Renderer(const Window& window, const RendererSpecification& specification = RendererSpecification());
		~Renderer();

		Renderer(const Renderer&) = delete;
		Renderer& operator=(const Renderer&) = delete;
		Renderer(Renderer&&) = delete;
		Renderer& operator=(Renderer&&) = delete;

		struct Statistics {
			std::uint32_t quadCount{ 0 };
			std::uint32_t drawCalls{ 0 };
			std::uint32_t culledSprites{ 0 };
			std::uint32_t glyphCount{ 0 };
			std::uint32_t quadCapacity{ 0 };
			std::uint32_t maxQuads{ 0 };
		};

		bool IsValid() const;
		void SetViewport(Vector2i position, Vector2i size);
		void ResetViewport();
		Vector2i GetViewportPosition() const;
		Vector2i GetViewportSize() const;
		bool HasCustomViewport() const;
		void SetPresentMode(PresentMode mode);
		PresentMode GetPresentMode() const;
		const Statistics& GetStatistics() const;
		void Clear();
		void Present();
		void SetClearColor(const Color& color);
		void BeginScene(OrthographicCamera& camera);
		void EndScene();
		void PushClipRectangle(Vector2f position, Vector2f size);
		void PopClipRectangle();
		void DrawSprite(const Texture2D& texture, const Transform& transform, const SpriteSpecification& specification = SpriteSpecification());
		void DrawSprite(const Texture2D& texture, const Transform& transform, const TextureRegion& region, const SpriteSpecification& specification = SpriteSpecification());
		void DrawNineSlice(const Texture2D& texture, const Transform& transform, const TextureRegion& region, const NineSliceSpecification& nineSliceSpecification, const SpriteSpecification& specification = SpriteSpecification());
		void DrawText(const Font& font, std::string_view text, const Transform& transform, const TextSpecification& specification = TextSpecification());
		Vector2f MeasureText(const Font& font, std::string_view text, const TextSpecification& specification) const;
		void DrawRectangle(const Transform& transform, const ShapeSpecification& specification = ShapeSpecification());
		void DrawCircle(const Transform& transform, const ShapeSpecification& specification = ShapeSpecification());
		void DrawTriangle(const Transform& transform, const ShapeSpecification& specification = ShapeSpecification());
		void DrawLine(Vector2f start, Vector2f end, const LineSpecification& specification = LineSpecification());

	private:
		friend class Shader;
		friend class Texture2D;

		::SDL_GPUDevice* GetNativeDevice() const;

	private:
		struct RendererData;
		std::unique_ptr<RendererData> m_Data;
	};

}

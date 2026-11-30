#pragma once

#include <filesystem>
#include <optional>
#include <string_view>

#include "BinaryEngine/Asset/Asset.h"
#include "BinaryEngine/Asset/AssetTypes.h"
#include "BinaryEngine/Core/Math.h"
#include "BinaryEngine/Renderer/RendererSpecification.h"

struct SDL_GPUDevice;
struct SDL_GPUTexture;

namespace BinaryEngine {

	class Renderer;

	struct TextureSpecification {
		std::optional<TextureFilter> Filter{};
	};

	class Texture2D : public Asset {
	public:
		Texture2D() = default;
		virtual ~Texture2D() override;

		Texture2D(const Texture2D&) = delete;
		Texture2D& operator=(const Texture2D&) = delete;
		Texture2D(Texture2D&&);
		Texture2D& operator=(Texture2D&&);

		static AssetType GetStaticAssetType() { return AssetType::Texture2D; }
		virtual AssetType GetAssetType() const override { return GetStaticAssetType(); }
		void Load(const std::filesystem::path& filePath, const Renderer& renderer, const TextureSpecification& specification = TextureSpecification());
		bool Create(const Renderer& renderer, const void* pixels, Vector2i size, std::string_view debugName, const TextureSpecification& specification = TextureSpecification());
		bool IsValid() const { return m_Texture != nullptr; }
		int GetWidth() const { return m_Size.x; }
		int GetHeight() const { return m_Size.y; }
		Vector2i GetSize() const { return m_Size; }

	private:
		friend class Renderer;
		::SDL_GPUTexture* GetNativeTexture() const { return m_Texture; }

	private:
		::SDL_GPUDevice* m_Device{ nullptr };
		::SDL_GPUTexture* m_Texture{ nullptr };
		Vector2i m_Size{ 0, 0 };
		std::optional<TextureFilter> m_Filter{};
	};

}
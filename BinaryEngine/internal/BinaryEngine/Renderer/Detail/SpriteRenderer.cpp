#include "pch.h"
#include "BinaryEngine/Renderer/Detail/SpriteRenderer.h"

#include "BinaryEngine/Renderer/Detail/QuadIndexBuffer.h"
#include "BinaryEngine/Renderer/Detail/RenderQueue.h"

namespace {

	constexpr std::string_view s_RendererName{ "Sprite" };

	struct SpriteVertex {
		BinaryEngine::Vector2f Position{ 0.0f, 0.0f };
		BinaryEngine::Vector2f TextureCoordinates{ 0.0f, 0.0f };
		BinaryEngine::Color VertexColor{};
	};

	static_assert(sizeof(SpriteVertex) == 20, "The sprite pipeline's vertex layout expects 20-byte vertices");

	constexpr std::uint32_t s_QuadVertexBytes{ BinaryEngine::Detail::s_VerticesPerQuad * static_cast<std::uint32_t>(sizeof(SpriteVertex)) };

	static_assert(std::uint64_t{ BinaryEngine::Detail::s_AbsoluteMaxQuads } * s_QuadVertexBytes <= std::numeric_limits<std::uint32_t>::max(), "SDL sizes GPU buffers in 32-bit bytes");

	void WriteQuadVertices(SpriteVertex* quadVertices, const BinaryEngine::Detail::SpriteCommand& command)
	{
		const float originX{ command.Origin.x };
		const float originY{ command.Origin.y };
		const float edgeXEndX{ originX + command.EdgeX.x };
		const float edgeXEndY{ originY + command.EdgeX.y };
		const float oppositeCornerX{ edgeXEndX + command.EdgeY.x };
		const float oppositeCornerY{ edgeXEndY + command.EdgeY.y };
		const float edgeYEndX{ originX + command.EdgeY.x };
		const float edgeYEndY{ originY + command.EdgeY.y };
		const float uvStartX{ command.UVStart.x };
		const float uvStartY{ command.UVStart.y };
		const float uvEndX{ command.UVEnd.x };
		const float uvEndY{ command.UVEnd.y };
		const BinaryEngine::Color vertexColor{ command.VertexColor };

		quadVertices[0].Position.x = originX;
		quadVertices[0].Position.y = originY;
		quadVertices[0].TextureCoordinates.x = uvStartX;
		quadVertices[0].TextureCoordinates.y = uvStartY;
		quadVertices[0].VertexColor = vertexColor;

		quadVertices[1].Position.x = edgeXEndX;
		quadVertices[1].Position.y = edgeXEndY;
		quadVertices[1].TextureCoordinates.x = uvEndX;
		quadVertices[1].TextureCoordinates.y = uvStartY;
		quadVertices[1].VertexColor = vertexColor;

		quadVertices[2].Position.x = oppositeCornerX;
		quadVertices[2].Position.y = oppositeCornerY;
		quadVertices[2].TextureCoordinates.x = uvEndX;
		quadVertices[2].TextureCoordinates.y = uvEndY;
		quadVertices[2].VertexColor = vertexColor;

		quadVertices[3].Position.x = edgeYEndX;
		quadVertices[3].Position.y = edgeYEndY;
		quadVertices[3].TextureCoordinates.x = uvStartX;
		quadVertices[3].TextureCoordinates.y = uvEndY;
		quadVertices[3].VertexColor = vertexColor;
	}

	SDL_GPUSampler* CreateSampler(SDL_GPUDevice* device, BinaryEngine::TextureFilter textureFilter)
	{
		const bool useLinearFiltering{ textureFilter == BinaryEngine::TextureFilter::Linear };
		const SDL_GPUFilter filter{ useLinearFiltering ? SDL_GPU_FILTER_LINEAR : SDL_GPU_FILTER_NEAREST };
		const SDL_GPUSamplerMipmapMode mipmapMode{ useLinearFiltering ? SDL_GPU_SAMPLERMIPMAPMODE_LINEAR : SDL_GPU_SAMPLERMIPMAPMODE_NEAREST };

		SDL_GPUSamplerCreateInfo samplerInfo{
			.min_filter{ filter },
			.mag_filter{ filter },
			.mipmap_mode{ mipmapMode },
			.address_mode_u{ SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE },
			.address_mode_v{ SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE },
			.address_mode_w{ SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE },
		};

		return SDL_CreateGPUSampler(device, &samplerInfo);
	}

}

namespace BinaryEngine::Detail {

	SpriteRenderer::SpriteRenderer(QuadIndexBuffer& indexBuffer) :
		QuadRenderer(indexBuffer, s_RendererName, static_cast<std::uint32_t>(sizeof(SpriteVertex)))
	{}

	bool SpriteRenderer::Initialise(::SDL_GPUDevice* device, ::SDL_Window* window, ::SDL_GPUShader* vertexShader, ::SDL_GPUShader* fragmentShader, const RendererSpecification& specification)
	{
		SDL_GPUVertexAttribute vertexAttributes[3]{
			{
				.location{ 0 },
				.buffer_slot{ 0 },
				.format{ SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2 },
				.offset{ static_cast<std::uint32_t>(offsetof(SpriteVertex, Position)) },
			},

			{
				.location{ 1 },
				.buffer_slot{ 0 },
				.format{ SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2 },
				.offset{ static_cast<std::uint32_t>(offsetof(SpriteVertex, TextureCoordinates)) },
			},

			{
				.location{ 2 },
				.buffer_slot{ 0 },
				.format{ SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM },
				.offset{ static_cast<std::uint32_t>(offsetof(SpriteVertex, VertexColor)) },
			},
		};

		if (!CreateQuadResources(device, window, vertexShader, fragmentShader, vertexAttributes, 3, specification))
		{
			return false;
		}

		for (std::size_t filterIndex{ 0 }; filterIndex < m_Samplers.size(); filterIndex++)
		{
			m_Samplers[filterIndex] = CreateSampler(device, static_cast<TextureFilter>(filterIndex));
			if (!m_Samplers[filterIndex])
			{
				CORE_ERROR("[Renderer] Failed to create sampler: {}", SDL_GetError());
				return false;
			}
		}

		m_Commands.reserve(specification.InitialQuadCapacity);
		return true;
	}

	bool SpriteRenderer::IsValid() const
	{
		return QuadRenderer::IsValid() && std::ranges::all_of(m_Samplers, [](const ::SDL_GPUSampler* sampler) { return sampler != nullptr; });
	}

	void SpriteRenderer::Release(::SDL_GPUDevice* device)
	{
		for (::SDL_GPUSampler*& sampler : m_Samplers)
		{
			if (sampler)
			{
				SDL_ReleaseGPUSampler(device, sampler);
				sampler = nullptr;
			}
		}

		QuadRenderer::Release(device);
	}

	void SpriteRenderer::ResetFrame()
	{
		m_Commands.clear();
	}

	void SpriteRenderer::DrawBatch(::SDL_GPURenderPass* renderPass, const RenderBatch& batch)
	{
		SDL_GPUTextureSamplerBinding textureBinding{
			.texture{ batch.Texture },
			.sampler{ m_Samplers[static_cast<std::size_t>(batch.Filter)] },
		};
		SDL_BindGPUFragmentSamplers(renderPass, 0, &textureBinding, 1);

		QuadRenderer::DrawBatch(renderPass, batch);
	}

	void SpriteRenderer::WriteVertices(void* destination, const std::vector<std::uint32_t>& drawOrder, std::uint32_t quadCount)
	{
		SpriteVertex* vertices{ static_cast<SpriteVertex*>(destination) };
		for (std::uint32_t quadSlot{ 0 }; quadSlot < quadCount; quadSlot++)
		{
			WriteQuadVertices(vertices + static_cast<std::size_t>(quadSlot) * s_VerticesPerQuad, m_Commands[drawOrder[quadSlot]]);
		}
	}

}

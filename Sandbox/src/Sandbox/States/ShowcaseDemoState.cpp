#include "pch.h"
#include "Sandbox/States/ShowcaseDemoState.h"

#include <BinaryEngine/Core/Color.h>
#include <BinaryEngine/Core/Transform.h>
#include <BinaryEngine/Event/MouseCodes.h>
#include <BinaryEngine/Input/Input.h>
#include <BinaryEngine/Renderer/Font.h>
#include <BinaryEngine/Renderer/NineSliceSpecification.h>
#include <BinaryEngine/Renderer/Renderer.h>
#include <BinaryEngine/Renderer/RendererSpecification.h>
#include <BinaryEngine/Renderer/RenderSpace.h>
#include <BinaryEngine/Renderer/ShapeSpecification.h>
#include <BinaryEngine/Renderer/SpriteSpecification.h>
#include <BinaryEngine/Renderer/TextSpecification.h>
#include <BinaryEngine/Renderer/Texture2D.h>
#include <BinaryEngine/Renderer/TextureRegion.h>
#include <BinaryEngine/Scene/Components.h>

namespace Sandbox {

	namespace {

		constexpr std::string_view s_HudText{ "Binary Engine\nWASD to move, scroll to zoom\nWalk over the red square, under the green circle\nMouse: hover and click the buttons, wheel over the list\nR: detach the moon, X: remove the planet, T: stretch the sun" };
		constexpr float s_HudTextSize{ 16.0f };
		constexpr float s_HudTextLeft{ 8.0f };
		constexpr float s_HudTextBaseline{ 20.0f };
		constexpr float s_HudTextZ{ 10.0f };
		constexpr float s_HudPanelZ{ 9.0f };
		constexpr float s_HudPanelPadding{ 3.0f };
		constexpr BinaryEngine::Color s_HudPanelColor{ 0x10, 0x10, 0x30, 0xC0 };
		constexpr BinaryEngine::Color s_HudBorderColor{ 0xFF, 0xFF, 0xFF, 0xFF };
		constexpr float s_ShapeSpinDegreesPerSecond{ 30.0f };
		constexpr float s_ShapeZ{ 2.0f };
		constexpr float s_ShapeSize{ 40.0f };
		constexpr float s_OutlineThickness{ 3.0f };
		constexpr float s_LineThickness{ 2.0f };
		constexpr float s_LineHalfLength{ 30.0f };
		constexpr BinaryEngine::Color s_FilledShapeColor{ 0xFF, 0xD7, 0x40, 0xFF };
		constexpr BinaryEngine::Color s_OutlinedShapeColor{ 0xFF, 0xFF, 0xFF, 0xFF };
		constexpr BinaryEngine::Color s_BelowPlayerColor{ 0xFF, 0x50, 0x50, 0xB0 };
		constexpr BinaryEngine::Color s_AbovePlayerColor{ 0x50, 0xFF, 0x70, 0xB0 };
		constexpr std::string_view s_UiAtlasPath{ "./resources/ui/ui_atlas.png" };
		constexpr BinaryEngine::TextureRegion s_PanelRegion{ { 24, 0 }, { 16, 16 } };
		constexpr BinaryEngine::NineSliceBorders s_PanelBorders{ 4, 4, 4, 4 };
		constexpr BinaryEngine::TextureRegion s_IconRegion{ { 0, 0 }, { 16, 16 } };
		constexpr float s_UiTextSize{ 12.0f };
		constexpr float s_UiPanelZ{ 20.0f };
		constexpr float s_UiIconZ{ 21.0f };
		constexpr float s_UiTextZ{ 22.0f };
		constexpr BinaryEngine::Color s_UiTextColor{ 0x10, 0x10, 0x30 };
		constexpr float s_ButtonWidth{ 120.0f };
		constexpr float s_ButtonHeight{ 28.0f };
		constexpr float s_ButtonMargin{ 8.0f };
		constexpr float s_ButtonSpacing{ 6.0f };
		constexpr float s_ButtonIconCenterX{ 14.0f };
		constexpr float s_ButtonLabelLeft{ 28.0f };
		constexpr BinaryEngine::Color s_ButtonIdleTint{ 0xA8, 0xB4, 0xD0 };
		constexpr BinaryEngine::Color s_ButtonHoverTint{ 0xFF, 0xFF, 0xFF };
		constexpr BinaryEngine::Color s_ButtonPressedTint{ 0x70, 0x88, 0xC0 };
		constexpr std::size_t s_FlashAllyButton{ 0 };
		constexpr std::size_t s_FadePlayerButton{ 1 };
		constexpr std::size_t s_ClipsButton{ 2 };
		constexpr std::array<std::string_view, 3> s_ButtonLabels{ "Flash ally", "Fade player", "Clips on/off" };
		constexpr BinaryEngine::Color s_AllyFlashTint{ 0xFF, 0x40, 0x40 };
		constexpr float s_AllyFlashSeconds{ 0.3f };
		constexpr std::uint8_t s_OpaqueAlpha{ 0xFF };
		constexpr std::uint8_t s_FadedAlpha{ 0x80 };
		constexpr BinaryEngine::TextureRegion s_FrameRegion{ { 0, 0 }, { 24, 24 } };
		constexpr BinaryEngine::NineSliceBorders s_FrameBorders{ 8, 8, 8, 8 };
		constexpr BinaryEngine::Vector2f s_FrameSize{ 102.0f, 46.0f };
		constexpr float s_FrameCenterX{ -40.0f };
		constexpr float s_FrameZ{ 2.0f };
		constexpr float s_FrameLabelZ{ 2.5f };
		constexpr float s_ListWidth{ 120.0f };
		constexpr float s_ListHeight{ 150.0f };
		constexpr float s_ListTop{ 112.0f };
		constexpr float s_ListBorder{ 4.0f };
		constexpr float s_ListTitleHeight{ 20.0f };
		constexpr float s_ListTitleLeft{ 4.0f };
		constexpr float s_ListRowHeight{ 20.0f };
		constexpr float s_ListRowIconCenterX{ 12.0f };
		constexpr float s_ListRowLabelLeft{ 24.0f };
		constexpr float s_ListInnerClipOverhang{ 24.0f };
		constexpr float s_ListScrollStep{ 20.0f };
		constexpr std::string_view s_ListTitle{ "Scroll list" };
		constexpr std::array<std::string_view, 12> s_ListRowLabels{ "Row 1", "Row 2", "Row 3", "Row 4", "Row 5", "Row 6", "Row 7", "Row 8", "Row 9", "Row 10", "Row 11", "Row 12" };
		constexpr float s_ListMaxScroll{ s_ListRowHeight * static_cast<float>(s_ListRowLabels.size()) - (s_ListHeight - 2.0f * s_ListBorder - s_ListTitleHeight) };
		constexpr BinaryEngine::Vector3f s_SunPosition{ 320.0f, 160.0f, 3.0f };
		constexpr BinaryEngine::Vector2f s_SunScale{ 2.0f, 2.0f };
		constexpr BinaryEngine::Vector2f s_StretchedSunScale{ 4.0f, 2.0f };
		constexpr BinaryEngine::Vector3f s_OrbitChildPosition{ 10.0f, 0.0f, 0.1f };
		constexpr BinaryEngine::Vector2f s_OrbitChildScale{ 0.5f, 0.5f };
		constexpr float s_SunSpinDegreesPerSecond{ 40.0f };
		constexpr float s_PlanetSpinDegreesPerSecond{ 120.0f };
		constexpr BinaryEngine::Color s_SunTint{ 0xFF, 0xD0, 0x40 };
		constexpr BinaryEngine::Color s_PlanetTint{ 0x80, 0xC0, 0xFF };
		constexpr BinaryEngine::Color s_MoonTint{ 0xA0, 0xA0, 0xA0 };

		struct FrameExample {
			float CenterY{};
			BinaryEngine::NineSliceFillMode Fill{ BinaryEngine::NineSliceFillMode::Stretch };
			std::string_view Label;
		};

		constexpr std::array<FrameExample, 3> s_FrameExamples{
			{
				{ 252.0f, BinaryEngine::NineSliceFillMode::Stretch, "Stretch" },
				{ 200.0f, BinaryEngine::NineSliceFillMode::Tile, "Tile" },
				{ 148.0f, BinaryEngine::NineSliceFillMode::TileFit, "TileFit" },
			}
		};

		BinaryEngine::Vector2f GetButtonTopLeft(std::size_t buttonIndex, float screenWidth)
		{
			return { screenWidth - s_ButtonMargin - s_ButtonWidth, s_ButtonMargin + static_cast<float>(buttonIndex) * (s_ButtonHeight + s_ButtonSpacing) };
		}

		BinaryEngine::Vector2f GetListTopLeft(float screenWidth)
		{
			return { screenWidth - s_ButtonMargin - s_ListWidth, s_ListTop };
		}

		bool IsInsideRectangle(BinaryEngine::Vector2f point, BinaryEngine::Vector2f topLeft, BinaryEngine::Vector2f size)
		{
			return point.x >= topLeft.x && point.x < topLeft.x + size.x && point.y >= topLeft.y && point.y < topLeft.y + size.y;
		}

		std::optional<std::size_t> FindButtonAt(BinaryEngine::Vector2f screenPosition, float screenWidth)
		{
			for (std::size_t buttonIndex{ 0 }; buttonIndex < s_ButtonLabels.size(); buttonIndex++)
			{
				if (IsInsideRectangle(screenPosition, GetButtonTopLeft(buttonIndex, screenWidth), { s_ButtonWidth, s_ButtonHeight }))
				{
					return buttonIndex;
				}
			}

			return std::nullopt;
		}
	}

	ShowcaseDemoState::ShowcaseDemoState(BinaryEngine::StateManager& stateManager, const BinaryEngine::Context& context) :
		State(stateManager, context)
	{
		APP_TRACE("[ShowcaseDemoState] Created");
	}

	ShowcaseDemoState::~ShowcaseDemoState()
	{
		APP_TRACE("[ShowcaseDemoState] Destroyed");
	}

	void ShowcaseDemoState::OnAttach()
	{
		APP_INFO("[ShowcaseDemoState] Attached");

		m_Context.renderer.SetClearColor(BinaryEngine::Color::Blue);

		m_CharacterTextureHandle = m_Context.assetManager.LoadAsset<BinaryEngine::Texture2D>("./resources/character/character_idle.png", m_Context.renderer);
		m_FontHandle = m_Context.assetManager.LoadAsset<BinaryEngine::Font>("./resources/fonts/OpenSans-Regular.ttf", m_Context.renderer);
		m_UiAtlasHandle = m_Context.assetManager.LoadAsset<BinaryEngine::Texture2D>(s_UiAtlasPath, m_Context.renderer, BinaryEngine::TextureSpecification{ .Filter{ BinaryEngine::TextureFilter::Nearest } });

		m_IdleClip = BinaryEngine::MakeStripClip({ 0, 0 }, { 16, 16 }, 4, 4, 0.15f, true);
		m_MovingClip = BinaryEngine::MakeStripClip({ 0, 0 }, { 16, 16 }, 4, 4, 0.06f, true);
		m_WaveClip = BinaryEngine::MakeStripClip({ 0, 0 }, { 16, 16 }, 4, 4, 0.10f, false);

		m_PlayerEntity = m_ActiveScene.CreateEntity("Player");
		auto& playerTransform = m_PlayerEntity.GetComponent<BinaryEngine::TransformComponent>();
		m_PlayerEntity.AddComponent<BinaryEngine::SpriteComponent>(m_CharacterTextureHandle, BinaryEngine::TextureRegion{ { 0, 0 }, { 16, 16 } });
		m_PlayerEntity.AddComponent<BinaryEngine::AnimationComponent>(&m_IdleClip);
		playerTransform.transform.Position = { 200.0f, 200.0f, 1.0f };

		m_AllyEntity = m_ActiveScene.CreateEntity("Ally");
		auto& allyTransform = m_AllyEntity.GetComponent<BinaryEngine::TransformComponent>();
		m_AllyEntity.AddComponent<BinaryEngine::SpriteComponent>(m_CharacterTextureHandle, BinaryEngine::TextureRegion{ { 0, 0 }, { 16, 16 } });
		m_AllyEntity.AddComponent<BinaryEngine::AnimationComponent>(&m_IdleClip);
		allyTransform.transform.Position = { 100.0f, 100.0f, 0.0f };
		allyTransform.transform.Scale = { 2.0f, 1.0f };

		BinaryEngine::TextSpecification nameTagSpec{
			.Size{ 16.0f },
			.FillColor{ BinaryEngine::Color::White },
			.Space{ BinaryEngine::RenderSpace::World },
			.Alignment{ BinaryEngine::TextAlignment::Center },
		};
		m_NameTagEntity = m_ActiveScene.CreateEntity("PlayerNameTag");
		m_NameTagEntity.AddComponent<BinaryEngine::TextComponent>(m_FontHandle, "Player", nameTagSpec);
		m_NameTagEntity.SetParent(m_PlayerEntity);
		m_NameTagEntity.GetComponent<BinaryEngine::LocalTransformComponent>().Transform.Position = { 0.0f, 14.0f, 4.0f };

		BinaryEngine::TextSpecification hudSpec{
			.Size{ s_HudTextSize },
			.FillColor{ BinaryEngine::Color::White },
			.Space{ BinaryEngine::RenderSpace::Screen },
			.Alignment{ BinaryEngine::TextAlignment::Left },
		};
		BinaryEngine::Entity hudEntity = m_ActiveScene.CreateEntity("Hud");
		auto& hudTransform = hudEntity.GetComponent<BinaryEngine::TransformComponent>();
		hudEntity.AddComponent<BinaryEngine::TextComponent>(m_FontHandle, std::string{ s_HudText }, hudSpec);
		hudTransform.transform.Position = { s_HudTextLeft, s_HudTextBaseline, s_HudTextZ };

		const std::shared_ptr<BinaryEngine::Font> font{ m_Context.assetManager.GetAsset<BinaryEngine::Font>(m_FontHandle) };
		if (font && font->IsValid())
		{
			const BinaryEngine::Vector2f hudTextBounds{ m_Context.renderer.MeasureText(*font, s_HudText, hudSpec) };
			const float textScale{ s_HudTextSize / font->GetPixelSize() };
			const float hudTextTop{ s_HudTextBaseline - font->GetAscent() * textScale };
			m_HudPanelCenter = { s_HudTextLeft + hudTextBounds.x * 0.5f, hudTextTop + hudTextBounds.y * 0.5f };
			m_HudPanelSize = { hudTextBounds.x + 2.0f * s_HudPanelPadding, hudTextBounds.y + 2.0f * s_HudPanelPadding };
			m_UiTextBaselineOffset = (font->GetAscent() + font->GetDescent()) * 0.5f * (s_UiTextSize / font->GetPixelSize());
		}

		const BinaryEngine::TextSpecification frameLabelSpecification{
			.Size{ s_UiTextSize },
			.Space{ BinaryEngine::RenderSpace::World },
			.Alignment{ BinaryEngine::TextAlignment::Center }
		};
		for (const FrameExample& example : s_FrameExamples)
		{
			BinaryEngine::Entity frameEntity = m_ActiveScene.CreateEntity(std::string{ example.Label } + " Frame");
			frameEntity.GetComponent<BinaryEngine::TransformComponent>().transform.Position = { s_FrameCenterX, example.CenterY, s_FrameZ };
			frameEntity.AddComponent<BinaryEngine::NineSliceComponent>(m_UiAtlasHandle, s_FrameRegion, BinaryEngine::NineSliceSpecification{ .Size{ s_FrameSize }, .Borders{ s_FrameBorders }, .HorizontalFill{ example.Fill }, .VerticalFill{ example.Fill } });
			BinaryEngine::Entity labelEntity = m_ActiveScene.CreateEntity(std::string(example.Label) + " Label");
			labelEntity.GetComponent<BinaryEngine::TransformComponent>().transform.Position = { s_FrameCenterX, example.CenterY - m_UiTextBaselineOffset, s_FrameLabelZ };
			labelEntity.AddComponent<BinaryEngine::TextComponent>(m_FontHandle, std::string{ example.Label }, frameLabelSpecification);
		}

		m_SunEntity = CreateOrbitBody("Sun", s_SunTint);
		m_SunEntity.GetComponent<BinaryEngine::TransformComponent>().transform = { .Position{ s_SunPosition }, .Scale{ s_SunScale } };
		CreatePlanet();
		CreateMoon();
	}

	void ShowcaseDemoState::OnDetach()
	{
		APP_INFO("[ShowcaseDemoState] Detached");
	}

	void ShowcaseDemoState::OnEvent(BinaryEngine::Event& event)
	{
		BinaryEngine::EventDispatcher dispatcher(event);
		dispatcher.Dispatch<BinaryEngine::MouseScrolledEvent>(BIND_FUNCTION(OnMouseScrolled));
		dispatcher.Dispatch<BinaryEngine::KeyPressedEvent>(BIND_FUNCTION(OnKeyPressed));
		dispatcher.Dispatch<BinaryEngine::MouseButtonPressedEvent>(BIND_FUNCTION(OnMouseButtonPressed));
		dispatcher.Dispatch<BinaryEngine::MouseButtonReleasedEvent>(BIND_FUNCTION(OnMouseButtonReleased));
	}

	void ShowcaseDemoState::OnUpdate(BinaryEngine::TimeStep dt)
	{
		auto& playerTransform = m_PlayerEntity.GetComponent<BinaryEngine::TransformComponent>().transform;

		if (BinaryEngine::Input::IsKeyPressed(BinaryEngine::Key::W))
		{
			playerTransform.Position.y += 100.f * dt.GetSeconds();
		}
		else if (BinaryEngine::Input::IsKeyPressed(BinaryEngine::Key::S))
		{
			playerTransform.Position.y -= 100.f * dt.GetSeconds();
		}

		if (BinaryEngine::Input::IsKeyPressed(BinaryEngine::Key::A))
		{
			playerTransform.Position.x -= 100.f * dt.GetSeconds();
		}
		else if (BinaryEngine::Input::IsKeyPressed(BinaryEngine::Key::D))
		{
			playerTransform.Position.x += 100.f * dt.GetSeconds();
		}

		m_Camera.SetPosition({ playerTransform.Position.x, playerTransform.Position.y, 1 });

		auto& playerAnimation = m_PlayerEntity.GetComponent<BinaryEngine::AnimationComponent>();
		const bool isPlayingOneShot{ playerAnimation.CurrentClip == &m_WaveClip && !playerAnimation.Finished };
		if (!isPlayingOneShot)
		{
			const bool isMoving{ BinaryEngine::Input::IsKeyPressed(BinaryEngine::Key::W)
				|| BinaryEngine::Input::IsKeyPressed(BinaryEngine::Key::A)
				|| BinaryEngine::Input::IsKeyPressed(BinaryEngine::Key::S)
				|| BinaryEngine::Input::IsKeyPressed(BinaryEngine::Key::D) };

			playerAnimation.Play(isMoving ? &m_MovingClip : &m_IdleClip);
		}

		m_ShapeAngleDegrees = std::fmod(m_ShapeAngleDegrees + s_ShapeSpinDegreesPerSecond * dt.GetSeconds(), 360.0f);

		float& sunRotation{ m_SunEntity.GetComponent<BinaryEngine::TransformComponent>().transform.Rotation };
		sunRotation = std::fmod(sunRotation + s_SunSpinDegreesPerSecond * dt.GetSeconds(), 360.0f);

		if (m_PlanetEntity.IsValid())
		{
			float& planetRotation{ m_PlanetEntity.GetComponent<BinaryEngine::LocalTransformComponent>().Transform.Rotation };
			planetRotation = std::fmod(planetRotation + s_PlanetSpinDegreesPerSecond * dt.GetSeconds(), 360.0f);
		}

		m_HoveredButtonIndex = FindButtonAt(m_Camera.WindowToScreen(BinaryEngine::Input::GetMousePosition()), m_Camera.GetScreenViewSize().x);

		if (m_AllyFlashSecondsLeft > 0.0f)
		{
			m_AllyFlashSecondsLeft -= dt.GetSeconds();
			if (m_AllyFlashSecondsLeft <= 0.0f)
			{
				m_AllyEntity.GetComponent<BinaryEngine::SpriteComponent>().Specification.Tint = BinaryEngine::Color::White;
			}
		}

		m_ActiveScene.OnUpdate(dt, m_Context.clock.GetInterpolationAlpha());
	}

	void ShowcaseDemoState::OnRender()
	{
		m_Context.renderer.BeginScene(m_Camera);
		m_ActiveScene.OnRender(m_Context.renderer, m_Context.assetManager);
		DrawShapes();
		DrawButtons();
		DrawScrollList();
		m_Context.renderer.EndScene();
	}

	void ShowcaseDemoState::DrawShapes()
	{
		BinaryEngine::Renderer& renderer{ m_Context.renderer };

		constexpr BinaryEngine::Vector2f shapeScale{ s_ShapeSize, s_ShapeSize };

		const BinaryEngine::ShapeSpecification filled{ .Color{ s_FilledShapeColor } };
		renderer.DrawRectangle({ .Position{ 270.0f, 320.0f, s_ShapeZ }, .Rotation{ m_ShapeAngleDegrees }, .Scale{ shapeScale } }, filled);
		renderer.DrawCircle({ .Position{ 330.0f, 320.0f, s_ShapeZ }, .Rotation{ m_ShapeAngleDegrees }, .Scale{ shapeScale } }, filled);
		renderer.DrawTriangle({ .Position{ 390.0f, 320.0f, s_ShapeZ }, .Rotation{ m_ShapeAngleDegrees }, .Scale{ shapeScale } }, filled);

		const BinaryEngine::ShapeSpecification outlined{ .Color{ s_OutlinedShapeColor }, .OutlineThickness{ s_OutlineThickness } };
		renderer.DrawRectangle({ .Position{ 270.0f, 270.0f, s_ShapeZ }, .Rotation{ m_ShapeAngleDegrees }, .Scale{ shapeScale } }, outlined);
		renderer.DrawCircle({ .Position{ 330.0f, 270.0f, s_ShapeZ }, .Rotation{ m_ShapeAngleDegrees }, .Scale{ shapeScale } }, outlined);
		renderer.DrawTriangle({ .Position{ 390.0f, 270.0f, s_ShapeZ }, .Rotation{ m_ShapeAngleDegrees }, .Scale{ shapeScale } }, outlined);

		const float angleRadians{ glm::radians(m_ShapeAngleDegrees) };
		const BinaryEngine::Vector2f lineCenter{ 450.0f, 295.0f };
		const BinaryEngine::Vector2f lineOffset{ std::cos(angleRadians) * s_LineHalfLength, std::sin(angleRadians) * s_LineHalfLength };
		renderer.DrawLine(lineCenter - lineOffset, lineCenter + lineOffset, { .Color{ s_OutlinedShapeColor }, .Thickness{ s_LineThickness }, .SortZ{ s_ShapeZ } });

		renderer.DrawRectangle({ .Position{ 260.0f, 200.0f, 0.5f }, .Scale{ 50.0f, 50.0f } }, { .Color{ s_BelowPlayerColor } });
		renderer.DrawCircle({ .Position{ 140.0f, 200.0f, 1.5f }, .Scale{ 50.0f, 50.0f } }, { .Color{ s_AbovePlayerColor } });

		const BinaryEngine::Transform hudPanel{ .Position{ m_HudPanelCenter.x, m_HudPanelCenter.y, s_HudPanelZ }, .Scale{ m_HudPanelSize.x, m_HudPanelSize.y } };
		renderer.DrawRectangle(hudPanel, { .Color{ s_HudPanelColor }, .Space{ BinaryEngine::RenderSpace::Screen } });
		renderer.DrawRectangle(hudPanel, { .Color{ s_HudBorderColor }, .OutlineThickness{ 1.0f }, .Space{ BinaryEngine::RenderSpace::Screen } });
	}

	void ShowcaseDemoState::DrawButtons()
	{
		const std::shared_ptr<BinaryEngine::Texture2D> atlas{ m_Context.assetManager.GetAsset<BinaryEngine::Texture2D>(m_UiAtlasHandle) };
		const std::shared_ptr<BinaryEngine::Texture2D> characterTexture{ m_Context.assetManager.GetAsset<BinaryEngine::Texture2D>(m_CharacterTextureHandle) };
		const std::shared_ptr<BinaryEngine::Font> font{ m_Context.assetManager.GetAsset<BinaryEngine::Font>(m_FontHandle) };
		if (!atlas || !characterTexture || !font)
		{
			return;
		}

		BinaryEngine::Renderer& renderer{ m_Context.renderer };
		const BinaryEngine::TextSpecification labelSpecification{ .Size{ s_UiTextSize }, .FillColor{ s_UiTextColor }, .Space{ BinaryEngine::RenderSpace::Screen } };
		const float screenWidth{ m_Camera.GetScreenViewSize().x };

		for (std::size_t buttonIndex{ 0 }; buttonIndex < s_ButtonLabels.size(); buttonIndex++)
		{
			const BinaryEngine::Vector2f topLeft{ GetButtonTopLeft(buttonIndex, screenWidth) };
			const float centerY{ topLeft.y + s_ButtonHeight * 0.5f };

			renderer.DrawNineSlice(*atlas, { .Position{ topLeft.x + s_ButtonWidth * 0.5f, centerY, s_UiPanelZ } }, s_PanelRegion, { .Size{ s_ButtonWidth, s_ButtonHeight }, .Borders{ s_PanelBorders } }, { .Tint{ GetButtonTint(buttonIndex) }, .Space{ BinaryEngine::RenderSpace::Screen } });
			renderer.DrawSprite(*characterTexture, { .Position{ topLeft.x + s_ButtonIconCenterX, centerY, s_UiIconZ } }, s_IconRegion, { .Space{ BinaryEngine::RenderSpace::Screen } });
			renderer.DrawText(*font, s_ButtonLabels[buttonIndex], { .Position{ topLeft.x + s_ButtonLabelLeft, centerY + m_UiTextBaselineOffset, s_UiTextZ } }, labelSpecification);
		}
	}

	void ShowcaseDemoState::DrawScrollList()
	{
		const auto atlas{ m_Context.assetManager.GetAsset<BinaryEngine::Texture2D>(m_UiAtlasHandle) };
		const auto characterTexture{ m_Context.assetManager.GetAsset<BinaryEngine::Texture2D>(m_CharacterTextureHandle) };
		const auto font{ m_Context.assetManager.GetAsset<BinaryEngine::Font>(m_FontHandle) };
		if (!atlas || !characterTexture || !font)
		{
			return;
		}

		BinaryEngine::Renderer& renderer{ m_Context.renderer };
		const BinaryEngine::TextSpecification labelSpecification{ .Size{ s_UiTextSize }, .FillColor{ s_UiTextColor }, .Space{ BinaryEngine::RenderSpace::Screen } };
		const BinaryEngine::Vector2f topLeft{ GetListTopLeft(m_Camera.GetScreenViewSize().x) };
		const BinaryEngine::Vector2f insideTopLeft{ topLeft + s_ListBorder };
		const float insideWidth{ s_ListWidth - 2.0f * s_ListBorder };
		const float rowsTop{ insideTopLeft.y + s_ListTitleHeight };

		renderer.DrawNineSlice(*atlas, { .Position{ topLeft.x + s_ListWidth * 0.5f, topLeft.y + s_ListHeight * 0.5f, s_UiPanelZ } }, s_PanelRegion, { .Size{ s_ListWidth, s_ListHeight }, .Borders{ s_PanelBorders } }, { .Tint{ s_ButtonIdleTint }, .Space{ BinaryEngine::RenderSpace::Screen } });

		if (m_ClipsEnabled)
		{
			renderer.PushClipRectangle(insideTopLeft, { insideWidth, s_ListHeight - 2.0f * s_ListBorder });
		}

		renderer.DrawText(*font, s_ListTitle, { .Position{ insideTopLeft.x + s_ListTitleLeft, insideTopLeft.y + s_ListTitleHeight * 0.5f + m_UiTextBaselineOffset, s_UiTextZ } }, labelSpecification);

		if (m_ClipsEnabled)
		{
			renderer.PushClipRectangle({ insideTopLeft.x, rowsTop }, { insideWidth, topLeft.y + s_ListHeight + s_ListInnerClipOverhang - rowsTop });
		}

		for (std::size_t rowIndex{ 0 }; rowIndex < s_ListRowLabels.size(); rowIndex++)
		{
			const float rowCenterY{ rowsTop + s_ListRowHeight * (static_cast<float>(rowIndex) + 0.5f) - m_ListScroll };
			renderer.DrawSprite(*characterTexture, { .Position{ insideTopLeft.x + s_ListRowIconCenterX, rowCenterY, s_UiIconZ } }, s_IconRegion, { .Space{ BinaryEngine::RenderSpace::Screen } });
			renderer.DrawText(*font, s_ListRowLabels[rowIndex], { .Position{ insideTopLeft.x + s_ListRowLabelLeft, rowCenterY + m_UiTextBaselineOffset, s_UiTextZ } }, labelSpecification);
		}

		if (m_ClipsEnabled)
		{
			renderer.PopClipRectangle();
			renderer.PopClipRectangle();
		}
	}

	bool ShowcaseDemoState::OnMouseScrolled(BinaryEngine::MouseScrolledEvent& event)
	{
		const BinaryEngine::Vector2f cursorPosition{ m_Camera.WindowToScreen(BinaryEngine::Input::GetMousePosition()) };
		if (IsInsideRectangle(cursorPosition, GetListTopLeft(m_Camera.GetScreenViewSize().x), { s_ListWidth, s_ListHeight }))
		{
			const float scrollStep{ event.GetOffsetY() > 0.0f ? -s_ListScrollStep : s_ListScrollStep };
			m_ListScroll = std::clamp(m_ListScroll + scrollStep, 0.0f, s_ListMaxScroll);
			return true;
		}

		const float zoomStep{ event.GetOffsetY() > 0.0f ? 1.1f : (1.0f / 1.1f) };
		m_Camera.SetZoom(m_Camera.GetZoom() * zoomStep);
		return true;
	}

	bool ShowcaseDemoState::OnKeyPressed(BinaryEngine::KeyPressedEvent& event)
	{
		switch (event.GetKeyCode())
		{
			case BinaryEngine::Key::Space:
			{
				m_PlayerEntity.GetComponent<BinaryEngine::AnimationComponent>().Play(&m_WaveClip);
				return true;
			}

			case BinaryEngine::Key::R:
			{
				if (!event.IsRepeat())
				{
					ToggleMoonAttachment();
				}
				return true;
			}

			case BinaryEngine::Key::T:
			{
				if (!event.IsRepeat())
				{
					ToggleSunStretch();
				}
				return true;
			}

			case BinaryEngine::Key::X:
			{
				if (!event.IsRepeat())
				{
					TogglePlanet();
				}
				return true;
			}

			default: return false;
		}
	}

	bool ShowcaseDemoState::OnMouseButtonPressed(BinaryEngine::MouseButtonPressedEvent& event)
	{
		if (event.GetButton() != BinaryEngine::Mouse::Left)
		{
			return false;
		}

		const std::optional<std::size_t> buttonIndex{ FindButtonAt(m_Camera.WindowToScreen(event.GetPosition()), m_Camera.GetScreenViewSize().x) };
		if (!buttonIndex.has_value())
		{
			return false;
		}

		m_PressedButtonIndex = buttonIndex;
		PressButton(*buttonIndex);
		return true;
	}

	bool ShowcaseDemoState::OnMouseButtonReleased(BinaryEngine::MouseButtonReleasedEvent& event)
	{
		if (event.GetButton() == BinaryEngine::Mouse::Left)
		{
			m_PressedButtonIndex.reset();
		}

		return false;
	}

	void ShowcaseDemoState::PressButton(std::size_t buttonIndex)
	{
		switch (buttonIndex)
		{
			case s_FlashAllyButton:
			{
				m_AllyEntity.GetComponent<BinaryEngine::SpriteComponent>().Specification.Tint = s_AllyFlashTint;
				m_AllyFlashSecondsLeft = s_AllyFlashSeconds;
				return;
			}

			case s_FadePlayerButton:
			{
				std::uint8_t& playerAlpha{ m_PlayerEntity.GetComponent<BinaryEngine::SpriteComponent>().Specification.Tint.alpha };
				playerAlpha = playerAlpha == s_OpaqueAlpha ? s_FadedAlpha : s_OpaqueAlpha;
				return;
			}

			case s_ClipsButton:
			{
				m_ClipsEnabled = !m_ClipsEnabled;
				return;
			}

			default: return;
		}
	}

	BinaryEngine::Entity ShowcaseDemoState::CreateOrbitBody(std::string_view name, BinaryEngine::Color tint)
	{
		BinaryEngine::Entity body{ m_ActiveScene.CreateEntity(std::string{ name }) };
		body.AddComponent<BinaryEngine::SpriteComponent>(m_CharacterTextureHandle, s_IconRegion).Specification.Tint = tint;
		return body;
	}

	void ShowcaseDemoState::CreatePlanet()
	{
		m_PlanetEntity = CreateOrbitBody("Planet", s_PlanetTint);
		m_PlanetEntity.SetParent(m_SunEntity);
		m_PlanetEntity.GetComponent<BinaryEngine::LocalTransformComponent>().Transform = { .Position{ s_OrbitChildPosition }, .Scale{ s_OrbitChildScale } };
	}

	void ShowcaseDemoState::CreateMoon()
	{
		m_MoonEntity = CreateOrbitBody("Moon", s_MoonTint);
		m_MoonEntity.SetParent(m_PlanetEntity);
		m_MoonEntity.GetComponent<BinaryEngine::LocalTransformComponent>().Transform = { .Position{ s_OrbitChildPosition }, .Scale{ s_OrbitChildScale } };
	}

	void ShowcaseDemoState::ToggleSunStretch()
	{
		m_SunStretched = !m_SunStretched;
		m_SunEntity.GetComponent<BinaryEngine::TransformComponent>().transform.Scale = m_SunStretched ? s_StretchedSunScale : s_SunScale;
	}

	void ShowcaseDemoState::ToggleMoonAttachment()
	{
		if (!m_PlanetEntity.IsValid())
		{
			return;
		}

		if (m_MoonEntity.GetParent())
		{
			m_MoonEntity.RemoveParent();
			return;
		}

		m_MoonEntity.SetParent(m_PlanetEntity);
	}

	void ShowcaseDemoState::TogglePlanet()
	{
		if (m_PlanetEntity.IsValid())
		{
			m_ActiveScene.DestroyEntity(m_PlanetEntity);
			return;
		}

		CreatePlanet();
		if (!m_MoonEntity.IsValid())
		{
			CreateMoon();
		}
	}

	BinaryEngine::Color ShowcaseDemoState::GetButtonTint(std::size_t buttonIndex) const
	{
		if (m_HoveredButtonIndex != buttonIndex)
		{
			return s_ButtonIdleTint;
		}

		return m_PressedButtonIndex == buttonIndex ? s_ButtonPressedTint : s_ButtonHoverTint;
	}

}
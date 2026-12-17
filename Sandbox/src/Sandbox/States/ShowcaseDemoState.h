#pragma once

#include <cstddef>
#include <optional>
#include <string_view>

#include <BinaryEngine/Asset/AssetTypes.h>
#include <BinaryEngine/Core/Color.h>
#include <BinaryEngine/Core/Math.h>
#include <BinaryEngine/Event/EventTypes.h>
#include <BinaryEngine/Renderer/AnimationClip.h>
#include <BinaryEngine/Renderer/OrthographicCamera.h>
#include <BinaryEngine/Scene/Entity.h>
#include <BinaryEngine/Scene/Scene.h>
#include <BinaryEngine/State/State.h>
#include <BinaryEngine/Window/Window.h>

namespace Sandbox {

	class ShowcaseDemoState : public BinaryEngine::State {
	public:
		ShowcaseDemoState(BinaryEngine::StateManager& stateManager, const BinaryEngine::Context& context);
		virtual ~ShowcaseDemoState() override;

		virtual void OnAttach() override;
		virtual void OnDetach() override;
		virtual void OnEvent(BinaryEngine::Event& event) override;
		virtual void OnUpdate(BinaryEngine::TimeStep dt) override;
		virtual void OnRender() override;

	private:
		bool OnMouseScrolled(BinaryEngine::MouseScrolledEvent& event);
		bool OnKeyPressed(BinaryEngine::KeyPressedEvent& event);
		bool OnMouseButtonPressed(BinaryEngine::MouseButtonPressedEvent& event);
		bool OnMouseButtonReleased(BinaryEngine::MouseButtonReleasedEvent& event);
		void PressButton(std::size_t buttonIndex);
		BinaryEngine::Color GetButtonTint(std::size_t buttonIndex) const;
		void DrawShapes();
		void DrawButtons();
		void DrawScrollList();
		BinaryEngine::Entity CreateOrbitBody(std::string_view name, BinaryEngine::Color tint);
		void CreatePlanet();
		void CreateMoon();
		void ToggleSunStretch();
		void ToggleMoonAttachment();
		void TogglePlanet();

	private:
		BinaryEngine::OrthographicCamera m_Camera{ m_Context.window.GetResolution(), m_Context.camera };
		BinaryEngine::AssetHandle m_CharacterTextureHandle;
		BinaryEngine::AssetHandle m_FontHandle;
		BinaryEngine::AssetHandle m_UiAtlasHandle;
		BinaryEngine::Scene m_ActiveScene;
		BinaryEngine::Entity m_PlayerEntity;
		BinaryEngine::Entity m_AllyEntity;
		BinaryEngine::Entity m_NameTagEntity;
		BinaryEngine::Entity m_SunEntity;
		BinaryEngine::Entity m_PlanetEntity;
		BinaryEngine::Entity m_MoonEntity;
		float m_ShapeAngleDegrees{ 0.0f };
		BinaryEngine::Vector2f m_HudPanelCenter{ 0.0f, 0.0f };
		BinaryEngine::Vector2f m_HudPanelSize{ 0.0f, 0.0f };
		float m_UiTextBaselineOffset{ 0.0f };
		std::optional<std::size_t> m_HoveredButtonIndex;
		std::optional<std::size_t> m_PressedButtonIndex;
		float m_AllyFlashSecondsLeft{ 0.0f };
		float m_ListScroll{ 0.0f };
		bool m_ClipsEnabled{ true };
		bool m_SunStretched{ false };

		BinaryEngine::AnimationClip m_IdleClip;
		BinaryEngine::AnimationClip m_MovingClip;
		BinaryEngine::AnimationClip m_WaveClip;
	};

}

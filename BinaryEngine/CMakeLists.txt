add_library(BinaryEngine STATIC)

set(BINARYENGINE_SOURCES
    "src/pch.h"
    "src/BinaryEngine/BinaryEngine.h"
    "src/BinaryEngine/Application.cpp"
    "src/BinaryEngine/Application.h"
    "src/BinaryEngine/ApplicationSpecification.h"
    "src/BinaryEngine/Core/Core.h"
    "src/BinaryEngine/Core/Assert.cpp"
    "src/BinaryEngine/Core/Assert.h"
    "src/BinaryEngine/Core/Math.h"
    "src/BinaryEngine/Core/Color.h"
    "src/BinaryEngine/Core/Timestep.h"
    "src/BinaryEngine/Core/FrameClock.cpp"
    "src/BinaryEngine/Core/FrameClock.h"
    "src/BinaryEngine/Core/FrameClockSpecification.h"
    "src/BinaryEngine/Core/Timer.h"
    "src/BinaryEngine/Core/Timer.cpp"
    "src/BinaryEngine/Core/UUID.cpp"
    "src/BinaryEngine/Core/UUID.h"
    "src/BinaryEngine/Core/Transform.h"
    "src/BinaryEngine/Core/Random.cpp"
    "src/BinaryEngine/Core/Random.h"
    "src/BinaryEngine/Core/RandomStream.cpp"
    "src/BinaryEngine/Core/RandomStream.h"
    "src/BinaryEngine/Window/Window.cpp"
    "src/BinaryEngine/Window/Window.h"
    "src/BinaryEngine/Window/WindowSpecification.h"
    "src/BinaryEngine/Renderer/Renderer.cpp"
    "src/BinaryEngine/Renderer/Renderer.h"
    "src/BinaryEngine/Renderer/RendererSpecification.h"
    "src/BinaryEngine/Renderer/RenderSpace.h"
    "src/BinaryEngine/Renderer/ShapeSpecification.h"
    "src/BinaryEngine/Renderer/SpriteSpecification.h"
    "src/BinaryEngine/Renderer/NineSliceSpecification.h"
    "src/BinaryEngine/Renderer/Texture2D.cpp"
    "src/BinaryEngine/Renderer/Texture2D.h"
    "src/BinaryEngine/Renderer/TextureRegion.h"
    "src/BinaryEngine/Renderer/Font.cpp"
    "src/BinaryEngine/Renderer/Font.h"
    "src/BinaryEngine/Renderer/TextSpecification.h"
    "src/BinaryEngine/Renderer/TextLayout.cpp"
    "src/BinaryEngine/Renderer/TextLayout.h"
    "src/BinaryEngine/Renderer/AnimationClip.h"
    "src/BinaryEngine/Renderer/Shader.cpp"
    "src/BinaryEngine/Renderer/Shader.h"
    "src/BinaryEngine/Renderer/OrthographicCamera.cpp"
    "src/BinaryEngine/Renderer/OrthographicCamera.h"
    "src/BinaryEngine/Renderer/CameraSpecification.h"
    "src/BinaryEngine/Log/Log.cpp"
    "src/BinaryEngine/Log/Log.h"
    "src/BinaryEngine/Log/LogSource.h"
    "src/BinaryEngine/Event/MouseCodes.h"
    "src/BinaryEngine/Event/ScanCodes.h"
    "src/BinaryEngine/Event/ScanCodes.cpp"
    "src/BinaryEngine/Event/KeyCodes.h"
    "src/BinaryEngine/Event/KeyCodes.cpp"
    "src/BinaryEngine/Event/Event.h"
    "src/BinaryEngine/Event/EventTypes.h"
    "src/BinaryEngine/State/State.h"
    "src/BinaryEngine/State/Context.h"
    "src/BinaryEngine/State/StateManager.cpp"
    "src/BinaryEngine/State/StateManager.h"
    "src/BinaryEngine/Input/Input.cpp"
    "src/BinaryEngine/Input/Input.h"
    "src/BinaryEngine/Asset/AssetTypes.h"
    "src/BinaryEngine/Asset/Asset.h"
    "src/BinaryEngine/Asset/AssetManager.cpp"
    "src/BinaryEngine/Asset/AssetManager.h"
    "src/BinaryEngine/Scene/Components.h"
    "src/BinaryEngine/Scene/Entity.h"
    "src/BinaryEngine/Scene/Scene.h"
    "src/BinaryEngine/Scene/Scene.cpp"
    "src/BinaryEngine/Scene/SceneSpecification.h"
    "src/BinaryEngine/Audio/AudioSpecification.h"
    "src/BinaryEngine/Audio/AudioTypes.h"
    "src/BinaryEngine/Audio/AudioEngine.cpp"
    "src/BinaryEngine/Audio/AudioEngine.h"
    "src/BinaryEngine/Audio/AudioAsset.h"
    "src/BinaryEngine/Audio/AudioClip.cpp"
    "src/BinaryEngine/Audio/AudioClip.h"
    "src/BinaryEngine/Audio/AudioScope.cpp"
    "src/BinaryEngine/Audio/AudioScope.h"
    "src/BinaryEngine/Audio/StreamingAudioClip.cpp"
    "src/BinaryEngine/Audio/StreamingAudioClip.h"
    "src/BinaryEngine/Physics/PhysicsSpecification.h"
    "src/BinaryEngine/Physics/PhysicsBody.cpp"
    "src/BinaryEngine/Physics/PhysicsBody.h"
    "src/BinaryEngine/Physics/PhysicsEvents.h"
    "src/BinaryEngine/Physics/PhysicsQueries.cpp"
    "src/BinaryEngine/Physics/PhysicsQueries.h"
    "src/BinaryEngine/Physics/PhysicsWorld.cpp"
    "src/BinaryEngine/Physics/PhysicsWorld.h"
    "src/BinaryEngine/Physics/PhysicsWorldSpecification.h"
    "src/BinaryEngine/Physics/PhysicsTypes.h"
    "src/BinaryEngine/Physics/CharacterController.cpp"
    "src/BinaryEngine/Physics/CharacterController.h"
    "src/BinaryEngine/Physics/CharacterControllerTypes.h"
    "internal/BinaryEngine/Audio/Detail/AudioCommand.h"
    "internal/BinaryEngine/Audio/Detail/Mixer.cpp"
    "internal/BinaryEngine/Audio/Detail/Mixer.h"
    "internal/BinaryEngine/Audio/Detail/SpscQueue.h"
    "internal/BinaryEngine/Audio/Detail/VoiceSource.cpp"
    "internal/BinaryEngine/Audio/Detail/VoiceSource.h"
    "internal/BinaryEngine/Physics/Detail/CharacterMovement.cpp"
    "internal/BinaryEngine/Physics/Detail/CharacterMovement.h"
    "internal/BinaryEngine/Physics/Detail/PhysicsGlobals.cpp"
    "internal/BinaryEngine/Physics/Detail/PhysicsGlobals.h"
    "internal/BinaryEngine/Physics/Detail/PhysicsConversions.h"
    "internal/BinaryEngine/Physics/Detail/PhysicsComponents.h"
    "internal/BinaryEngine/Renderer/Detail/BatchRenderer.h"
    "internal/BinaryEngine/Renderer/Detail/BatchRendererType.h"
    "internal/BinaryEngine/Renderer/Detail/QuadIndexBuffer.cpp"
    "internal/BinaryEngine/Renderer/Detail/QuadIndexBuffer.h"
    "internal/BinaryEngine/Renderer/Detail/QuadRenderer.cpp"
    "internal/BinaryEngine/Renderer/Detail/QuadRenderer.h"
    "internal/BinaryEngine/Renderer/Detail/RenderQueue.cpp"
    "internal/BinaryEngine/Renderer/Detail/RenderQueue.h"
    "internal/BinaryEngine/Renderer/Detail/RenderState.h"
    "internal/BinaryEngine/Renderer/Detail/ShapeRenderer.cpp"
    "internal/BinaryEngine/Renderer/Detail/ShapeRenderer.h"
    "internal/BinaryEngine/Renderer/Detail/SpriteRenderer.cpp"
    "internal/BinaryEngine/Renderer/Detail/SpriteRenderer.h"
    "internal/BinaryEngine/Scene/Detail/SceneHierarchy.cpp"
    "internal/BinaryEngine/Scene/Detail/SceneHierarchy.h"
)

set(BASE_OUTPUT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/bin")
set_target_properties(BinaryEngine PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${BASE_OUTPUT_DIR}
)

source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" PREFIX "" FILES ${BINARYENGINE_SOURCES})
source_group("Precompiled Headers" REGULAR_EXPRESSION ".*pch.*")

target_sources(BinaryEngine PRIVATE ${BINARYENGINE_SOURCES})

target_compile_features(BinaryEngine PRIVATE cxx_std_20)
target_include_directories(BinaryEngine PUBLIC src PRIVATE internal)
target_precompile_headers(BinaryEngine PRIVATE src/pch.h)

option(BINARY_ENGINE_LOGGING_DISABLE "Disable Logging" OFF)
option(BINARY_ENGINE_ASSERTS_DISABLE "Disable Asserts" OFF)
option(BINARY_ENGINE_TIMERS_DISABLE "Disable Timers" OFF)

target_compile_definitions(BinaryEngine PUBLIC ENTT_ID_TYPE=std::uint64_t)

if(BINARY_ENGINE_LOGGING_DISABLE)
    message(STATUS "BinaryEngine: Logging is Disabled (BINARY_ENGINE_LOGGING_DISABLE=ON)")
endif()
target_compile_definitions(BinaryEngine PUBLIC $<$<OR:$<CONFIG:Dist>,$<BOOL:${BINARY_ENGINE_LOGGING_DISABLE}>>:BINARY_ENGINE_LOGGING_DISABLE>)
if(BINARY_ENGINE_ASSERTS_DISABLE)
    message(STATUS "BinaryEngine: Asserts are Disabled (BINARY_ENGINE_ASSERTS_DISABLE=ON)")
endif()
target_compile_definitions(BinaryEngine PUBLIC $<$<OR:$<CONFIG:Dist>,$<BOOL:${BINARY_ENGINE_ASSERTS_DISABLE}>>:BINARY_ENGINE_ASSERTS_DISABLE>)
target_compile_definitions(BinaryEngine PUBLIC $<$<CONFIG:Debug,RelWithDebInfo>:BINARY_ENGINE_DEBUG_ASSERTS>)
if(BINARY_ENGINE_TIMERS_DISABLE)
    message(STATUS "BinaryEngine: Timers are Disabled (BINARY_ENGINE_TIMERS_DISABLE=ON)")
endif()
target_compile_definitions(BinaryEngine PUBLIC $<$<OR:$<CONFIG:Dist>,$<BOOL:${BINARY_ENGINE_TIMERS_DISABLE}>>:BINARY_ENGINE_TIMERS_DISABLE>)

target_link_libraries(BinaryEngine PUBLIC glm::glm spdlog::spdlog EnTT::EnTT PRIVATE stb SDL3::SDL3-static box2d::box2d ProjectWarnings)
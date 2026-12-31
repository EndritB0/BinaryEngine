# BinaryEngine

BinaryEngine is a 2D Game Engine written in C++20 and built with SDL3 and other libraries. It is a static library that provides rendering, physics, audio and an entity component system. It is a personal project I use to teach myself concepts about both C++ and Game Engine Development.

![The Platformer demo](https://github.com/user-attachments/assets/c9a01df7-26a8-4002-ae61-67232a0704e8)

## About

After my final year of University, I created BinaryEngine to learn how games and game engines work behind the scenes by using this project to showcase my research. Its goal is to provide a set of tools that a developer can use in any way they want to reach their own goals for their project.

This project is open for anyone to use, for games or other applications. Pull requests are welcome to improve the library. It supports Windows and Linux and has a wide range of tools and features to make a complete 2D game. Currently, there is no built-in Editor and macOS is supported in theory, but untested.

## Features

Renderer
- Runs on SDL3 GPU API, with Vulkan/Direct3D 12 and Metal
- Batch Renderer, groups sprites to reduce number of draw calls
- Shapes (rectangle, triangle, circle, line) drawn with signed distance functions (SDFs)
- Supports World and Screen Space, tints, 9 Slices and clip rectangles
- Draw Order set by the Z-Value of Transform::Position
- Orthographic Camera with several viewport modes and a zoom

Scenes
- Entity Component System (ECS) built on EnTT
- Parent and Child entities, child nodes positioned by a LocalTransformComponent
- Built-in components like SpriteComponent, AnimationComponent and NineSliceComponent

Physics
- Box2D rigid bodies with box, circle and capsule colliders
- Collision and Trigger Events
- Raycasts, shape casts and overlap queries
- Character Controller for both top-down and side-view games

Audio
- Software mixer that runs on the audio thread
- Separate Volume Buses, for example one for music and another for sound effects
- Supports fading, looping and streamed music

Core
- State Stack for Menus, Levels and Overlays
- Fixed Timestep with interpolation for smooth physics movement
- Handle-based Asset System
- Keeps Rendering while window is dragged or resized
- Macro Based Logging, Asserts and Timers that can be disabled

## Gallery

![The Physics demo](https://github.com/user-attachments/assets/e2c0c5e2-f286-4e38-96cc-4ffadb4342fc)

![The Showcase demo](https://github.com/user-attachments/assets/8c466033-3d6d-4f59-9a30-382164a1c527)

See [all nine demos](docs/Demos.md), with their controls and what each one shows.

## Platforms

| Platform | Status | Graphics API | Tested with |
| --- | --- | --- | --- |
| Windows 10/11 | Supported | Direct3D 12, Vulkan | Visual Studio 2022 |
| Linux | Supported | Vulkan | Ubuntu, GCC |
| macOS | Untested | Metal | - |

*Clang isn't supported yet.*

## Build Project

This section is just to build the Engine and the Sandbox. If you wish to use the engine in your own game/project, please see [Include BinaryEngine](#include-binaryengine).

### Windows (MSVC)

Requirements:

- CMake 3.25 or newer
- Git
- Visual Studio 2022, with the "Desktop development with C++" workload

1. Clone the repository:

```bash
git clone https://github.com/EndritB0/BinaryEngine.git
```

2. Run `GenerateProject.bat` to create the build files. This also downloads all the dependencies, so please have an internet connection.

3. Then open `build/BinaryEngine.sln`, choose the Release configuration and press F5 to run Sandbox.

### Windows (CMake)

To build this project, run the commands in the repository's root folder.

Requirements:

- CMake 3.25 or newer
- Git
- Visual Studio 2022, with the "Desktop development with C++" workload

1. Clone the repository:

```bash
git clone https://github.com/EndritB0/BinaryEngine.git
```

2. Run `GenerateProject.bat` to create the build files, or generate them with:

```bash
cmake -S . -B build
```

3. Then compile the project and run Sandbox:

```bash
cmake --build build --config Release --target Sandbox
./Sandbox/bin/Release/Sandbox.exe
```

### Linux (CMake)

To build this project, run the commands in the repository's root folder.

Requirements:

- CMake 3.25 or newer
- Git
- GCC
- [SDL's build dependencies](https://github.com/libsdl-org/SDL/blob/release-3.4.10/docs/README-linux.md).

1. Clone the repository:

```bash
git clone https://github.com/EndritB0/BinaryEngine.git
```

2. Generate the build files with:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
```

3. Then compile the project and run Sandbox:

```bash
cmake --build build --target Sandbox --parallel
./Sandbox/bin/Sandbox
```

Please run Sandbox from the root folder, because it loads its files from `./resources`. Press F1 to F9 to switch demos and Esc to quit.

## Include BinaryEngine

To use BinaryEngine in your own project, add it to your `CMakeLists.txt`. CMake downloads it for you, so you don't need to clone this repository.

```cmake
cmake_minimum_required(VERSION 3.25)
project(MyGame LANGUAGES C CXX)

include(FetchContent)
FetchContent_Declare(
    BinaryEngine
    GIT_REPOSITORY https://github.com/EndritB0/BinaryEngine.git
    GIT_TAG main
)
FetchContent_MakeAvailable(BinaryEngine)

add_executable(MyGame main.cpp)
target_compile_features(MyGame PRIVATE cxx_std_20)
target_link_libraries(MyGame PRIVATE BinaryEngine)

# The engine loads its shaders from ./resources/shader
add_custom_command(TARGET MyGame POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${BinaryEngine_SOURCE_DIR}/resources/shader"
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/shader"
)

# Makes Visual Studio run the game from the project folder
set_target_properties(MyGame PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)
```

This `main.cpp` opens an empty window:

```cpp
#include <BinaryEngine/BinaryEngine.h>

class WindowState : public BinaryEngine::State {
public:
	using State::State;

	void OnEvent(BinaryEngine::Event&) override {}
	void OnUpdate(BinaryEngine::TimeStep) override {}
	void OnRender() override {}
};

int main()
{
	BinaryEngine::ApplicationSpecification specification{
		.Window{
			.Title{ "Basic Window" },
			.Resolution{ 640, 360 },
		},
	};

	BinaryEngine::Log::Init(specification.Window.Title);

	BinaryEngine::Application app(specification);
	app.Add<WindowState>();
	app.Run();
}
```

Build your game and run it from your projects working directory:

Windows Example: 

```bash
cmake -S . -B build
cmake --build build --config Release --target MyGame
./build/Release/MyGame.exe
```

Linux Example:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target MyGame
./build/MyGame
```

Use the Debug or Release configuration. The engine also adds one called Dist, but it doesn't optimise your game's own code yet.

## Roadmap

Planned Features:

- **UI Widgets:** Buttons, Panels, Other Controls using the ECS
- **Editor:** Bundled program that is used to view and build scenes
- **Project Files:** Create, save and open game projects

## Dependencies

| Library | Version | Used for |
| --- | --- | --- |
| [SDL3](https://github.com/libsdl-org/SDL) | 3.4.10 | Windowing, input, GPU access and audio output |
| [Box2D](https://github.com/erincatto/box2d) | 3.2.0 | Physics |
| [EnTT](https://github.com/skypjack/entt) | 3.16.0 | Entity component system |
| [glm](https://github.com/g-truc/glm) | 1.0.3 | Maths |
| [spdlog](https://github.com/gabime/spdlog) | 1.17.0 | Logging |
| [stb](https://github.com/nothings/stb) | master | Loading images, fonts and audio |

## Credits

- Character sprite: [Platformer/Metroidvania asset pack](https://o-lobster.itch.io/platformmetroidvania-pixel-art-asset-pack) by [o_lobster](https://o-lobster.itch.io)
- Sounds: listed in [resources/audio/CREDITS.txt](resources/audio/CREDITS.txt)
- Font: Open Sans, under the [SIL Open Font License](resources/fonts/OFL.txt)

## License

BinaryEngine is released under the [MIT License](LICENSE).

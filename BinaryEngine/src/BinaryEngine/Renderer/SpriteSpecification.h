#pragma once

#include "BinaryEngine/Core/Color.h"
#include "BinaryEngine/Renderer/RenderSpace.h"

namespace BinaryEngine {

	struct SpriteSpecification {
		Color Tint{ Color::White };
		RenderSpace Space{ RenderSpace::World };
	};

}

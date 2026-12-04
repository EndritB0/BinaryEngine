#pragma once

#include <cstdint>

#include "BinaryEngine/Core/Math.h"

namespace BinaryEngine {

	struct NineSliceBorders {
		std::int32_t Left{ 0 };
		std::int32_t Right{ 0 };
		std::int32_t Top{ 0 };
		std::int32_t Bottom{ 0 };
	};

	struct NineSliceSpecification {
		Vector2f Size{ 0.0f, 0.0f };
		NineSliceBorders Borders{};
	};

}

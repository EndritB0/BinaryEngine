#pragma once

#include "BinaryEngine/Core/Math.h"

namespace BinaryEngine {

	struct Transform {
		Vector3f Position{ 0.0f, 0.0f, 0.0f };
		float Rotation{ 0.0f };
		Vector2f Scale{ 1.0f, 1.0f };
	};

}
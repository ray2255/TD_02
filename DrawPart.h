#pragma once
#include <Novice.h>
#include "Vector2.h"
#include <cmath>

inline void DrawPart(
	int texture,
	int width, int height,
	Vector2 pivot, Vector2 anchor,
	float scaleX, float scaleY,
	float angle,
	unsigned int color = WHITE,
	int srcX = 0
)
{
	const float c = std::cos(angle);
	const float s = std::sin(angle);


	auto toScreen = [&](float x, float y)->Vector2
		{
			x = (x - pivot.x) * scaleX;
			y = (y - pivot.y) * scaleY;
			return{
				anchor.x + x * c - y * s,
				anchor.y + x * s + y * c,
			};
		};
	const float w = static_cast<float>(width);
	const float h = static_cast<float>(height);

	const Vector2 lt = toScreen(0.0f, 0.0f);
	const Vector2 rt = toScreen(w, 0.0f);
	const Vector2 lb = toScreen(0.0f, h);
	const Vector2 rb = toScreen(w, h);

	Novice::DrawQuad(
		static_cast<int>(lt.x), static_cast<int>(lt.y),
		static_cast<int>(rt.x), static_cast<int>(rt.y),
		static_cast<int>(lb.x), static_cast<int>(lb.y),
		static_cast<int>(rb.x), static_cast<int>(rb.y),
		srcX, 0, width, height, texture, color
	);

}
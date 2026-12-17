#pragma once

#include <DirectXMath.h>

#include <vector>

class Cardioid
{
public:

	const float radius;

	const float offset;

	DirectX::XMFLOAT2 center;

	std::vector<DirectX::XMFLOAT2> points;

	Cardioid(const float radius, const float offset, const DirectX::XMFLOAT2& center, const size_t pointNum) :
		radius(radius),
		offset(offset),
		center(center),
		points(pointNum)
	{
		for (size_t i = 0; i < pointNum; i++)
		{
			const float rads = 2.f * static_cast<float>(i) / static_cast<float>(pointNum) * DirectX::XM_PI + offset;

			const float x = center.x + radius * cosf(rads);

			const float y = center.y + radius * sinf(rads);

			points[i] = DirectX::XMFLOAT2(x, y);
		}
	}
};

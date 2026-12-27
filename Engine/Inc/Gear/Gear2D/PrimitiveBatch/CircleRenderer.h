#pragma once

#ifndef _GEAR_CORE_GEAR2D_PRIMITIVEBATCH_CIRCLERENDERER_H_
#define _GEAR_CORE_GEAR2D_PRIMITIVEBATCH_CIRCLERENDERER_H_

#include <Gear/Core/D3D12Core/GraphicsState.h>

#include <Gear/Core/D3D12Core/Shader.h>

#include <Gear/Gear2D/PrimitiveBatch/RenderStateOverrides.h>

#include <Gear/Resource/BufferView.h>

#include <Gear/Utils/Memory.h>

#include <cstdint>

namespace Gear::Core
{
	class GraphicsContext;
}

namespace Gear::Core::Gear2D
{
	class CircleRenderer
	{
	public:

		CircleRenderer();

		~CircleRenderer();

		void beginFrame();

		void flush(GraphicsContext& context, const RenderStateOverrides& renderStates);

		void endFrame(GraphicsContext& context);

		void addCircle(const float x,
		               const float y,
		               const float radius,
		               const float width,
		               const float r,
		               const float g,
		               const float b,
		               const float a);

		bool hasData() const;

	private:

		D3D12Core::ShaderPtr circleVS;

		D3D12Core::ShaderPtr circleGS;

		D3D12Core::ShaderPtr primitivePS;

		D3D12Core::GraphicsStatePtr state;

		static constexpr uint32_t floatsPerInstance = 8u;

		static constexpr uint32_t maxCircleNum = 50000u;

		static constexpr uint32_t maxFloatCount = maxCircleNum * floatsPerInstance;

		Resource::BufferViewPtr vertexBuffer;

		UniquePtr<float[]> vertices;

		//以float为单位的写入位置
		uint32_t idx;

		//当前批次在vertices中的起始位置
		uint32_t batchStart;
	};
}

#endif // !_GEAR_CORE_GEAR2D_PRIMITIVEBATCH_CIRCLERENDERER_H_

#pragma once

#ifndef _GEAR_CORE_GEAR2D_PRIMITIVEBATCH_RCLINERENDERER_H_
#define _GEAR_CORE_GEAR2D_PRIMITIVEBATCH_RCLINERENDERER_H_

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
	class RCLineRenderer
	{
	public:

		RCLineRenderer();

		~RCLineRenderer();

		void beginFrame();

		void flush(GraphicsContext& context, const RenderStateOverrides& renderStates);

		void endFrame(GraphicsContext& context);

		void addRoundCapLine(const float x1,
		                     const float y1,
		                     const float x2,
		                     const float y2,
		                     const float startWidth,
		                     const float endWidth,
		                     const float r,
		                     const float g,
		                     const float b,
		                     const float a);

		bool hasData() const;

	private:

		D3D12Core::ShaderPtr rcLineVS;

		D3D12Core::ShaderPtr rcLineGS;

		D3D12Core::ShaderPtr primitivePS;

		D3D12Core::GraphicsStatePtr state;

		static constexpr uint32_t floatsPerVertex = 7u;

		static constexpr uint32_t floatsPerLine = floatsPerVertex * 2u;

		static constexpr uint32_t maxLineNum = 150000u;

		static constexpr uint32_t maxFloatCount = maxLineNum * floatsPerLine;

		Resource::BufferViewPtr vertexBuffer;

		UniquePtr<float[]> vertices;

		//以float为单位的写入位置
		uint32_t idx;

		//当前批次在vertices中的起始位置
		uint32_t batchStart;
	};
}

#endif // !_GEAR_CORE_GEAR2D_PRIMITIVEBATCH_RCLINERENDERER_H_

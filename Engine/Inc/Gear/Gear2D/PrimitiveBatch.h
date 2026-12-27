#pragma once

#ifndef _GEAR_CORE_GEAR2D_PRIMITIVEBATCH_H_
#define _GEAR_CORE_GEAR2D_PRIMITIVEBATCH_H_

#include "PrimitiveBatch/LineRenderer.h"

#include "PrimitiveBatch/CircleRenderer.h"

#include "PrimitiveBatch/RCLineRenderer.h"

#include "PrimitiveBatch/RenderStateOverrides.h"

namespace Gear::Core
{
	class GraphicsContext;
}

namespace Gear
{
	namespace Core
	{
		namespace Gear2D
		{
			class PrimitiveBatch
			{
			public:

				PrimitiveBatch() = delete;

				PrimitiveBatch(const PrimitiveBatch&) = delete;

				void operator=(const PrimitiveBatch&) = delete;

				PrimitiveBatch(GraphicsContext* const context);

				~PrimitiveBatch();

				//每一帧开始时调用
				void beginFrame();

				//每一帧结束时调用
				void endFrame();

				//画直线
				void drawLine(const float x1,
				              const float y1,
				              const float x2,
				              const float y2,
				              const float width,
				              const float r,
				              const float g,
				              const float b,
				              const float a);

				void drawLine(const float x1,
				              const float y1,
				              const float x2,
				              const float y2,
				              const float startWidth,
				              const float endWidth,
				              const float r,
				              const float g,
				              const float b,
				              const float a);

				//画圆
				void drawCircle(const float x,
				                const float y,
				                const float radius,
				                const float width,
				                const float r,
				                const float g,
				                const float b,
				                const float a);

				//画圆角直线
				void drawRoundCapLine(const float x1,
				                      const float y1,
				                      const float x2,
				                      const float y2,
				                      const float width,
				                      const float r,
				                      const float g,
				                      const float b,
				                      const float a);

				void drawRoundCapLine(const float x1,
				                      const float y1,
				                      const float x2,
				                      const float y2,
				                      const float startWidth,
				                      const float endWidth,
				                      const float r,
				                      const float g,
				                      const float b,
				                      const float a);

				//设置本次flush使用的混合状态，flush后自动清除，不继承到后续flush
				void setBlendState(const D3D12_BLEND_DESC& blendState);

				//设置本次flush使用的光栅化状态，flush后自动清除，不继承到后续flush
				void setRasterizerState(const D3D12_RASTERIZER_DESC& rasterizerState);

				//设置本次flush使用的深度模板状态，flush后自动清除，不继承到后续flush
				void setDepthStencilState(const D3D12_DEPTH_STENCIL_DESC& depthStencilState);

				//清除本次flush的混合状态覆盖
				void clearBlendState();

				//清除本次flush的光栅化状态覆盖
				void clearRasterizerState();

				//清除本次flush的深度模板状态覆盖
				void clearDepthStencilState();

				//清除本次flush的全部三态覆盖
				void clearRenderStates();

				//结束当前的渲染批次，进行图像绘制
				void flush();

			private:

				GraphicsContext* context;

				RenderStateOverrides renderStateOverrides;

				LineRenderer lineRenderer;

				CircleRenderer circleRenderer;

				RCLineRenderer roundCapLineRenderer;
			};
		}
	}
}

#endif // !_GEAR_CORE_GEAR2D_PRIMITIVEBATCH_H_

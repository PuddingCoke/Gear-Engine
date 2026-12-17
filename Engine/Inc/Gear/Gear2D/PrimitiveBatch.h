#pragma once

#ifndef _GEAR_CORE_GEAR2D_PRIMITIVEBATCH_H_
#define _GEAR_CORE_GEAR2D_PRIMITIVEBATCH_H_

#include "PrimitiveBatch/LineRenderer.h"

#include "PrimitiveBatch/CircleRenderer.h"

#include "PrimitiveBatch/RCLineRenderer.h"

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

				//结束当前的渲染批次，进行图像绘制
				void flush();

			private:

				GraphicsContext* context;

				LineRenderer lineRenderer;

				CircleRenderer circleRenderer;

				RCLineRenderer roundCapLineRenderer;
			};
		}
	}
}

#endif // !_GEAR_CORE_GEAR2D_PRIMITIVEBATCH_H_

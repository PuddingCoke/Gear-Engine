#include <Gear/Gear2D/PrimitiveBatch.h>

#include <Gear/Core/GraphicsContext.h>

namespace Gear::Core::Gear2D
{
	PrimitiveBatch::PrimitiveBatch(GraphicsContext* const context) : context(context)
	{
	}

	PrimitiveBatch::~PrimitiveBatch() = default;

	void PrimitiveBatch::beginFrame()
	{
		lineRenderer.beginFrame();

		circleRenderer.beginFrame();

		roundCapLineRenderer.beginFrame();
	}

	void PrimitiveBatch::endFrame()
	{
		lineRenderer.endFrame(*context);

		circleRenderer.endFrame(*context);

		roundCapLineRenderer.endFrame(*context);
	}

	void PrimitiveBatch::drawLine(const float x1,
	                              const float y1,
	                              const float x2,
	                              const float y2,
	                              const float width,
	                              const float r,
	                              const float g,
	                              const float b,
	                              const float a)
	{
		drawLine(x1, y1, x2, y2, width, width, r, g, b, a);
	}

	void PrimitiveBatch::drawLine(const float x1,
	                              const float y1,
	                              const float x2,
	                              const float y2,
	                              const float startWidth,
	                              const float endWidth,
	                              const float r,
	                              const float g,
	                              const float b,
	                              const float a)
	{
		lineRenderer.addLine(x1, y1, x2, y2, startWidth, endWidth, r, g, b, a);
	}

	void PrimitiveBatch::drawCircle(const float x,
	                                const float y,
	                                const float radius,
	                                const float width,
	                                const float r,
	                                const float g,
	                                const float b,
	                                const float a)
	{
		circleRenderer.addCircle(x, y, radius, width, r, g, b, a);
	}

	void PrimitiveBatch::drawRoundCapLine(const float x1,
	                                      const float y1,
	                                      const float x2,
	                                      const float y2,
	                                      const float width,
	                                      const float r,
	                                      const float g,
	                                      const float b,
	                                      const float a)
	{
		drawRoundCapLine(x1, y1, x2, y2, width, width, r, g, b, a);
	}

	void PrimitiveBatch::drawRoundCapLine(const float x1,
	                                      const float y1,
	                                      const float x2,
	                                      const float y2,
	                                      const float startWidth,
	                                      const float endWidth,
	                                      const float r,
	                                      const float g,
	                                      const float b,
	                                      const float a)
	{
		roundCapLineRenderer.addRoundCapLine(x1, y1, x2, y2, startWidth, endWidth, r, g, b, a);
	}

	void PrimitiveBatch::setBlendState(const D3D12_BLEND_DESC& blendState)
	{
		renderStateOverrides.blendState = blendState;
	}

	void PrimitiveBatch::setRasterizerState(const D3D12_RASTERIZER_DESC& rasterizerState)
	{
		renderStateOverrides.rasterizerState = rasterizerState;
	}

	void PrimitiveBatch::setDepthStencilState(const D3D12_DEPTH_STENCIL_DESC& depthStencilState)
	{
		renderStateOverrides.depthStencilState = depthStencilState;
	}

	void PrimitiveBatch::clearBlendState()
	{
		renderStateOverrides.blendState.reset();
	}

	void PrimitiveBatch::clearRasterizerState()
	{
		renderStateOverrides.rasterizerState.reset();
	}

	void PrimitiveBatch::clearDepthStencilState()
	{
		renderStateOverrides.depthStencilState.reset();
	}

	void PrimitiveBatch::clearRenderStates()
	{
		renderStateOverrides = {};
	}

	void PrimitiveBatch::flush()
	{
		lineRenderer.flush(*context, renderStateOverrides);

		circleRenderer.flush(*context, renderStateOverrides);

		roundCapLineRenderer.flush(*context, renderStateOverrides);

		//三态覆盖仅作用于本次flush，不继承到下一次flush
		renderStateOverrides = {};
	}
}

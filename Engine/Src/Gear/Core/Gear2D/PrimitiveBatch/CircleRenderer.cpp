#include <Gear/Gear2D/PrimitiveBatch/CircleRenderer.h>

#include <Gear/Core/GraphicsContext.h>

#include <Gear/Core/PipelineStateBuilder.h>

#include <Gear/Core/PipelineStateHelper.h>

#include <Gear/Core/ResourceManager.h>

#include <Gear/Core/TOPOLOGY.h>

#include <CompiledShaders/PrimitiveBatch/PrimitiveBatchCircle.gs.h>

#include <CompiledShaders/PrimitiveBatch/PrimitiveBatchCircle.vs.h>

#include <CompiledShaders/PrimitiveBatch/PrimitiveBatch.ps.h>

namespace Gear::Core::Gear2D
{
	CircleRenderer::CircleRenderer() :
		vertexBuffer(
			ResourceManager::createStructuredBufferView(sizeof(float) * floatsPerInstance,
	                                                    sizeof(float) * static_cast<uint64_t>(maxFloatCount),
	                                                    false,
	                                                    false,
	                                                    true,
	                                                    true)),
		vertices(makeUnique<float[]>(maxFloatCount)),
		idx(0u),
		batchStart(0u)
	{
		circleVS =
			D3D12Core::Shader::create(g_PrimitiveBatchCircleVSBytes, sizeof(g_PrimitiveBatchCircleVSBytes));

		circleGS =
			D3D12Core::Shader::create(g_PrimitiveBatchCircleGSBytes, sizeof(g_PrimitiveBatchCircleGSBytes));

		primitivePS = D3D12Core::Shader::create(g_PrimitiveBatchPSBytes, sizeof(g_PrimitiveBatchPSBytes));

		const InputElementDesc layout[] = { InputElementDesc(0u, InputClass::PERINSTANCE, 1u, 0u),
			                                InputElementDesc(0u, InputClass::PERINSTANCE, 1u, 8u),
			                                InputElementDesc(0u, InputClass::PERINSTANCE, 1u, 12u),
			                                InputElementDesc(0u, InputClass::PERINSTANCE, 1u, 16u) };

		state = PipelineStateBuilder()
		            .setVS(*circleVS)
		            .setGS(*circleGS)
		            .setPS(*primitivePS)
		            .setInputElements(layout)
		            .setBlendState(PipelineStateHelper::blendDefault)
		            .setRasterizerState(PipelineStateHelper::rasterCullNone)
		            .setDepthStencilState(PipelineStateHelper::depthCompareNone)
		            .build();
	}

	CircleRenderer::~CircleRenderer() = default;

	void CircleRenderer::beginFrame()
	{
		idx = 0u;

		batchStart = 0u;
	}

	void CircleRenderer::flush(GraphicsContext& context, const RenderStateOverrides& renderStates)
	{
		if (!hasData())
		{
			return;
		}

		const uint32_t instanceStart = batchStart / floatsPerInstance;

		const uint32_t instanceCount = (idx - batchStart) / floatsPerInstance;

		context.setPipelineState(*state);

		//动态三态必须在setPipelineState之后设置，否则会被丢弃
		if (renderStates.blendState)
		{
			context.setBlendState(*renderStates.blendState);
		}

		if (renderStates.rasterizerState)
		{
			context.setRasterizerState(*renderStates.rasterizerState);
		}

		if (renderStates.depthStencilState)
		{
			context.setDepthStencilState(*renderStates.depthStencilState);
		}

		context.setPrimitiveTopology(TOPOLOGY::POINTLIST);

		context.setVertexBuffers({ *vertexBuffer }, 0u);

		context.draw(1u, instanceCount, 0u, instanceStart);

		batchStart = idx;
	}

	void CircleRenderer::endFrame(GraphicsContext& context)
	{
		if (idx > 0u)
		{
			context.updateBuffer(*vertexBuffer, vertices.get(), static_cast<uint32_t>(sizeof(float) * idx));
		}

		idx = 0u;

		batchStart = 0u;
	}

	void CircleRenderer::addCircle(const float x,
	                               const float y,
	                               const float radius,
	                               const float width,
	                               const float r,
	                               const float g,
	                               const float b,
	                               const float a)
	{
		if (radius < 1.f)
		{
			return;
		}

		if (idx + floatsPerInstance > maxFloatCount)
		{
			return;
		}

		float* const instance = vertices.get() + idx;

		instance[0] = x;
		instance[1] = y;
		instance[2] = radius;
		instance[3] = width;
		instance[4] = r;
		instance[5] = g;
		instance[6] = b;
		instance[7] = a;

		idx += floatsPerInstance;
	}

	bool CircleRenderer::hasData() const
	{
		return idx > batchStart;
	}
}

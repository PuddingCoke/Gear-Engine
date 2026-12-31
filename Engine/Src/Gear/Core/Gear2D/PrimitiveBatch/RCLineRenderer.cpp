#include <Gear/Gear2D/PrimitiveBatch/RCLineRenderer.h>

#include <Gear/Core/GraphicsContext.h>

#include <Gear/Core/PipelineStateBuilder.h>

#include <Gear/Core/PipelineStateHelper.h>

#include <Gear/Core/ResourceManager.h>

#include <Gear/Core/TOPOLOGY.h>

#include <CompiledShaders/PrimitiveBatch/PrimitiveBatchRCLine.gs.h>

#include <CompiledShaders/PrimitiveBatch/PrimitiveBatchRCLine.vs.h>

#include <CompiledShaders/PrimitiveBatch/PrimitiveBatch.ps.h>

namespace Gear::Core::Gear2D
{
	RCLineRenderer::RCLineRenderer() :
		vertexBuffer(
			ResourceManager::createStructuredBufferView(sizeof(float) * floatsPerVertex,
	                                                    sizeof(float) * static_cast<uint64_t>(maxFloatCount),
	                                                    false,
	                                                    false,
	                                                    true,
	                                                    true)),
		vertices(makeUnique<float[]>(maxFloatCount)),
		idx(0u),
		batchStart(0u)
	{
		rcLineVS =
			D3D12Core::Shader::create(g_PrimitiveBatchRCLineVSBytes, sizeof(g_PrimitiveBatchRCLineVSBytes));

		rcLineGS =
			D3D12Core::Shader::create(g_PrimitiveBatchRCLineGSBytes, sizeof(g_PrimitiveBatchRCLineGSBytes));

		primitivePS = D3D12Core::Shader::create(g_PrimitiveBatchPSBytes, sizeof(g_PrimitiveBatchPSBytes));

		const InputElementDesc layout[] = { InputElementDesc(0u, InputClass::PERVERTEX, 0u, 0u),
			                                InputElementDesc(0u, InputClass::PERVERTEX, 0u, 8u),
			                                InputElementDesc(0u, InputClass::PERVERTEX, 0u, 12u) };

		state = PipelineStateBuilder()
		            .setVS(*rcLineVS)
		            .setGS(*rcLineGS)
		            .setPS(*primitivePS)
		            .setInputElements(layout)
		            .setBlendState(PipelineStateHelper::blendDefault)
		            .setRasterizerState(PipelineStateHelper::rasterCullNone)
		            .setDepthStencilState(PipelineStateHelper::depthCompareNone)
		            .build();
	}

	RCLineRenderer::~RCLineRenderer() = default;

	void RCLineRenderer::beginFrame()
	{
		idx = 0u;

		batchStart = 0u;
	}

	void RCLineRenderer::flush(GraphicsContext& context, const RenderStateOverrides& renderStates)
	{
		if (!hasData())
		{
			return;
		}

		const uint32_t vertexStart = batchStart / floatsPerVertex;

		const uint32_t vertexCount = (idx - batchStart) / floatsPerVertex;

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

		context.setPrimitiveTopology(TOPOLOGY::LINELIST);

		context.setVertexBuffers({ *vertexBuffer }, 0u);

		context.draw(vertexCount, 1u, vertexStart, 0u);

		batchStart = idx;
	}

	void RCLineRenderer::endFrame(GraphicsContext& context)
	{
		if (idx > 0u)
		{
			context.updateBuffer(*vertexBuffer, vertices.get(), static_cast<uint32_t>(sizeof(float) * idx));
		}

		idx = 0u;

		batchStart = 0u;
	}

	void RCLineRenderer::addRoundCapLine(const float x1,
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
		if (idx + floatsPerLine > maxFloatCount)
		{
			return;
		}

		const float startHalfWidth = startWidth / 2.f;

		const float endHalfWidth = endWidth / 2.f;

		float* const vertex = vertices.get() + idx;

		vertex[0] = x1;
		vertex[1] = y1;
		vertex[2] = startHalfWidth;
		vertex[3] = r;
		vertex[4] = g;
		vertex[5] = b;
		vertex[6] = a;
		vertex[7] = x2;
		vertex[8] = y2;
		vertex[9] = endHalfWidth;
		vertex[10] = r;
		vertex[11] = g;
		vertex[12] = b;
		vertex[13] = a;

		idx += floatsPerLine;
	}

	bool RCLineRenderer::hasData() const
	{
		return idx > batchStart;
	}
}

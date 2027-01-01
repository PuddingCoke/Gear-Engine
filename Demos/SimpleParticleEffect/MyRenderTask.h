#pragma once

#include <Gear/Core/RenderTask.h>

#include <Gear/DevEssential.h>

class MyRenderTask : public RenderTask
{
public:

	MyRenderTask()
	{
		particleVS = Shader::create(L"Particle.vs.hlsl");

		particleGS = Shader::create(L"Particle.gs.hlsl");

		particlePS = Shader::create(L"Particle.ps.hlsl");

		particleComputeState = PipelineStateBuilder::build(Shader::create(L"Particle.cs.hlsl"));

		particleRenderState = PipelineStateBuilder()
		                          .setInputElements({ InputElementDesc(0), InputElementDesc(1) })
		                          .setBlendState(PipelineStateHelper::blendAddtive)
		                          .setRasterizerState(PipelineStateHelper::rasterCullBack)
		                          .setDepthStencilState(PipelineStateHelper::depthCompareLess)
		                          .setVS(*particleVS)
		                          .setGS(*particleGS)
		                          .setPS(*particlePS)
		                          .build();

		bloomEffect = BloomEffect::create(*resManager, Graphics::getWidth(), Graphics::getHeight());

		msaaSampleLevel = D3D12Core::SAMPLE::getMaxSampleLevel();

		const uint32_t msaaSampleQuality = D3D12Core::SAMPLE::getMaxSampleQuality();

		originTexture = ResourceManager::createGraphicsTexture(Graphics::getWidth(),
		                                                       Graphics::getHeight(),
		                                                       FMT::RGBA16F,
		                                                       1,
		                                                       msaaSampleLevel,
		                                                       msaaSampleQuality,
		                                                       false,
		                                                       DirectX::Colors::Black);

		resolveTexture = ResourceManager::createGraphicsTexture(
			Graphics::getWidth(), Graphics::getHeight(), FMT::RGBA16F, 1, 1, false, DirectX::Colors::Black);

		depthTexture = ResourceManager::createDepthTextureView(Graphics::getWidth(),
		                                                       Graphics::getHeight(),
		                                                       FMT::D32F,
		                                                       1,
		                                                       msaaSampleLevel,
		                                                       msaaSampleQuality,
		                                                       false);

		originTexture->getTexture()->setName(L"SimpleParticleEffect MSAA Render Texture");

		resolveTexture->getTexture()->setName(L"SimpleParticleEffect Resolved Texture");

		depthTexture->getTexture()->setName(L"SimpleParticleEffect MSAA Depth Texture");

		{
			UniquePtr<DirectX::XMFLOAT4[]> positions = makeUnique<DirectX::XMFLOAT4[]>(numParticles);

			UniquePtr<DirectX::XMFLOAT4[]> colors = makeUnique<DirectX::XMFLOAT4[]>(numParticles);

			for (uint32_t i = 0; i < numParticles; i++)
			{
				const float radius = 0.3f * Random::genFloat() + 0.3f;

				const float theta = Random::genFloat() * Math::twoPi;

				const float phi = Random::genFloat() * Math::twoPi;

				positions[i] = DirectX::XMFLOAT4(radius * cosf(theta) * sinf(phi),
				                                 radius * cosf(theta) * cosf(phi),
				                                 radius * sinf(theta),
				                                 1.f);

				if (radius < 0.4f)
				{
					colors[i] = DirectX::XMFLOAT4(1.f, 1.f, 1.f, 1.f);
				}
				else
				{
					colors[i] = DirectX::XMFLOAT4(1.f, 1.f, radius * 0.4f + 0.1f, 1.f);
				}
			}

			positionBuffer = resManager->createTypedBufferView(FMT::RGBA32F,
			                                                   sizeof(DirectX::XMFLOAT4) * numParticles,
			                                                   false,
			                                                   true,
			                                                   true,
			                                                   false,
			                                                   false,
			                                                   positions.get());

			colorBuffer = resManager->createTypedBufferView(FMT::RGBA32F,
			                                                sizeof(DirectX::XMFLOAT4) * numParticles,
			                                                false,
			                                                false,
			                                                true,
			                                                false,
			                                                false,
			                                                colors.get());
		}

		Graphics::setExposure(0.6f);

		Graphics::setGamma(1.f);

		bloomEffect->setThreshold(1.0f);

		simulationParam = { 0.18f, 4 };
	}

	~MyRenderTask()
	{
	}

	void imGuiCall() override
	{
		ImGui::Begin("Simulation Param & Particle Param");

		ImGui::SliderFloat("Dissipative Factor", &simulationParam.dissipativeFactor, 0.f, 0.2f);

		ImGui::SliderInt("Simulation Steps", &simulationParam.simulationSteps, 1, 8);

		ImGui::Text("MSAA: %ux", static_cast<unsigned>(1u << msaaSampleLevel));

		ImGui::End();

		bloomEffect->imGuiCall();
	}

protected:

	void recordCommand() override
	{
		context->setRenderTargets({ originTexture->getRTVMip(0) }, depthTexture->getDSVMip(0));

		context->setVertexBuffers({ *positionBuffer, *colorBuffer }, 0);

		context->setPipelineState(*particleComputeState);

		SETCONSTS({
			context->setCSConstants({ positionBuffer->getUAVIndex() }, co);

			context->setCSConstants(simulationParam, co);
		});

		context->dispatchDim(numParticles, 1, 1);

		context->setPipelineState(*particleRenderState);

		context->setViewportSimple(Graphics::getWidth(), Graphics::getHeight());

		context->setPrimitiveTopology(TOPOLOGY::POINTLIST);

		SETCONSTS({ context->setGSConstants(simulationParam, co); });

		context->clearRenderTarget(originTexture->getRTVMip(0), DirectX::Colors::Black);

		context->clearDepthStencil(depthTexture->getDSVMip(0), CLEARFLAG::DEPTH, 1.0f, 0);

		context->draw(numParticles, 1, 0, 0);

		context->resolveSubresource(resolveTexture->getResolveDesc(0u), originTexture->getResolveDesc(0u));

		auto bloomTexture = bloomEffect->process(*resolveTexture);

		auto toneMappedTexture = ToneMapEffect::process(*context, *bloomTexture);

		auto gammaCorrectedTexture = GammaCorrectEffect::process(*context, *toneMappedTexture);

		blit(*gammaCorrectedTexture);
	}

private:

	constexpr static uint32_t numParticles = 50000;

	struct SimulationParam
	{
		float dissipativeFactor;
		int simulationSteps;
	} simulationParam;

	BloomEffectPtr bloomEffect;

	ComputeStatePtr particleComputeState;

	GraphicsStatePtr particleRenderState;

	ShaderPtr particleVS;

	ShaderPtr particleGS;

	ShaderPtr particlePS;

	RenderTextureViewPtr originTexture;

	RenderTextureViewPtr resolveTexture;

	DepthTextureViewPtr depthTexture;

	BufferViewPtr positionBuffer;

	BufferViewPtr colorBuffer;

	uint32_t msaaSampleLevel = 0u;
};

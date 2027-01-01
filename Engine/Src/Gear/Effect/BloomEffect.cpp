#include <Gear/Effect/BloomEffect.h>

#include <Gear/Core/GlobalShader.h>

#include <Gear/Utils/File.h>

#include <CompiledShaders/Bloom/BloomDownSample.ps.h>

#include <CompiledShaders/Bloom/BloomThresholdDownSample.ps.h>

#include <CompiledShaders/Bloom/BloomUpsample.ps.h>

#include <CompiledShaders/Bloom/BloomFinal.ps.h>

namespace Gear::Effect
{
	BloomEffectPtr BloomEffect::create(ResourceManager& refResManager,
	                                   const uint32_t width,
	                                   const uint32_t height)
	{
		return makeUnique<BloomEffect>(refResManager, width, height);
	}

	BloomEffect::BloomEffect(ResourceManager& refResManager, const uint32_t width, const uint32_t height) :
		EffectBase(refResManager),
		outputTexture(ResourceManager::createGraphicsTexture(width, height, FMT::RGBA16F, 1, 1, false)),
		lensDirtTexture(
			refResManager.createRenderTextureView(Utils::File::EngineAssetsPath(L"bloom_dirt_mask.png")))
	{
		bloomThresholdDownSample =
			Shader::create(g_BloomThresholdDownSamplePSBytes, sizeof(g_BloomThresholdDownSamplePSBytes));
		bloomDownSample = Shader::create(g_BloomDownSamplePSBytes, sizeof(g_BloomDownSamplePSBytes));
		bloomUpSample = Shader::create(g_BloomUpsamplePSBytes, sizeof(g_BloomUpsamplePSBytes));
		bloomFinal = Shader::create(g_BloomFinalPSBytes, sizeof(g_BloomFinalPSBytes));

		for (uint32_t i = 0; i < blurSteps; i++)
		{
			const DirectX::XMUINT2 resolutions = DirectX::XMUINT2(
				Utils::Math::max(1u, width >> (i + 1)), Utils::Math::max(1u, height >> (i + 1)));

			swapTexture[i] = ResourceManager::createSwapTexture([=]
			{
				return ResourceManager::createRenderTextureView(
					resolutions.x, resolutions.y, FMT::RGBA16F, 1, 1, false);
			});

			swapTexture[i]->setName(L"Bloom Mip " + std::to_wstring(i + 1));
		}

		bloomParam.threshold = 1.f;
		bloomParam.intensity = 1.f;
		bloomParam.softThreshold = 1.f;
		bloomParam.lensDirtIntensity = 1.f;

		auto getDefaultBuilder = []
		{
			return PipelineStateBuilder()
			    .setBlendState(PipelineStateHelper::blendReplace)
			    .setVS(*GlobalShader::getFullScreenVS())
			    .setRasterizerState(PipelineStateHelper::rasterCullNone)
			    .setDepthStencilState(PipelineStateHelper::depthCompareNone);
		};

		bloomThresholdDownSampleState = getDefaultBuilder().setPS(*bloomThresholdDownSample).build();

		bloomDownSampleState = getDefaultBuilder().setPS(*bloomDownSample).build();

		bloomUpSampleState = getDefaultBuilder()
		                         .setPS(*bloomUpSample)
		                         .setBlendState(PipelineStateHelper::blendAddtive)
		                         .build();

		bloomFinalState = getDefaultBuilder().setPS(*bloomFinal).build();
	}

	BloomEffect::~BloomEffect()
	{
	}

	RenderTextureView* BloomEffect::process(RenderTextureView& inputTexture)
	{
		context->beginEvent("BloomEffect");

		context->setPrimitiveTopology(TOPOLOGY::TRIANGLELIST);

		processCod(inputTexture);

		context->endEvent();

		return outputTexture.get();
	}

	void BloomEffect::processCod(RenderTextureView& inputTexture)
	{
		const uint32_t useKarisAverageFlag = useKarisAverage ? 1u : 0u;

		context->setViewportSimple(swapTexture[0]->get2Dimension());
		context->setPipelineState(*bloomThresholdDownSampleState);
		context->setRenderTargets({ swapTexture[0]->getRTVMip(0) }, {});
		SETCONSTS({
			context->setPSConstants({ inputTexture.getAllSRVIndex() }, co);
			context->setPSConstants(1, &bloomParam.threshold, co);
			context->setPSConstants(1, &bloomParam.softThreshold, co);
			context->setPSConstants(1, &useKarisAverageFlag, co);
		});
		context->drawQuad();
		swapTexture[0]->swap();

		context->setPipelineState(*bloomDownSampleState);

		for (uint32_t i = 0; i < blurSteps - 1; i++)
		{
			context->setViewportSimple(swapTexture[i + 1]->get2Dimension());
			context->setRenderTargets({ swapTexture[i + 1]->getRTVMip(0) }, {});
			SETCONSTS({ context->setPSConstants({ swapTexture[i]->getAllSRVIndex() }, co); });
			context->drawQuad();
			swapTexture[i + 1]->swap();
		}

		//把 mip1~mip5 的降采样结果切到 write()，mip6 保持在 read() 作为累加起点
		for (uint32_t i = 0; i < blurSteps - 1; i++)
		{
			swapTexture[i]->swap();
		}

		for (uint32_t i = 0; i < blurSteps - 1; i++)
		{
			const uint32_t level = blurSteps - 2 - i;

			context->setViewportSimple(swapTexture[level]->get2Dimension());
			context->setPipelineState(*bloomUpSampleState);
			context->setRenderTargets({ swapTexture[level]->getRTVMip(0) }, {});
			SETCONSTS({
				context->setPSConstants({ swapTexture[level + 1]->getAllSRVIndex() }, co);
				context->setPSConstants(1, &tentRadius, co);
			});
			context->drawQuad();
			swapTexture[level]->swap();
		}

		context->setViewportSimple(outputTexture->get2Dimension());
		context->setPipelineState(*bloomFinalState);
		context->setRenderTargets({ outputTexture->getRTVMip(0) }, {});
		SETCONSTS({
			context->setPSConstants({ inputTexture.getAllSRVIndex(),
			                          swapTexture[0]->getAllSRVIndex(),
			                          lensDirtTexture->getAllSRVIndex() },
			                        co);
			context->setPSConstants(4, &bloomParam, co);
			context->setPSConstants(1, &tentRadius, co);
		});
		context->drawQuad();
	}

	void BloomEffect::imGuiCall()
	{
		ImGui::Begin("Bloom Effect");
		ImGui::SliderFloat("Threshold", &bloomParam.threshold, 0.0f, 1.f);
		ImGui::SliderFloat("SoftThreshold", &bloomParam.softThreshold, 0.0f, 1.f);
		ImGui::SliderFloat("Intensity", &bloomParam.intensity, 0.0f, 4.f);
		ImGui::SliderFloat("Lens Dirt Intensity", &bloomParam.lensDirtIntensity, 0.f, 10.f);
		ImGui::SliderFloat("Tent Radius", &tentRadius, 0.5f, 4.0f);
		ImGui::Checkbox("Karis Average", &useKarisAverage);
		ImGui::End();
	}

	void BloomEffect::setThreshold(const float threshold)
	{
		bloomParam.threshold = threshold;
	}

	void BloomEffect::setIntensity(const float intensity)
	{
		bloomParam.intensity = intensity;
	}

	void BloomEffect::setSoftThreshold(const float softThreshold)
	{
		bloomParam.softThreshold = softThreshold;
	}

	void BloomEffect::setUseKarisAverage(const bool enabled)
	{
		useKarisAverage = enabled;
	}

	void BloomEffect::setTentRadius(const float radius)
	{
		tentRadius = radius;
	}
}

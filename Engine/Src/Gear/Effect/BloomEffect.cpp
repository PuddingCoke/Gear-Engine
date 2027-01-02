#include <Gear/Effect/BloomEffect.h>

#include <Gear/Core/GlobalShader.h>

#include <Gear/Utils/File.h>

#include <CompiledShaders/Bloom/BloomDownSample.ps.h>

#include <CompiledShaders/Bloom/BloomThresholdDownSample.ps.h>

#include <CompiledShaders/Bloom/BloomUpsample.ps.h>

#include <CompiledShaders/Bloom/BloomComposite.ps.h>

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
		bloomComposite = Shader::create(g_BloomCompositePSBytes, sizeof(g_BloomCompositePSBytes));

		const uint32_t mipWidth = Utils::Math::max(1u, width >> 1);

		const uint32_t mipHeight = Utils::Math::max(1u, height >> 1);

		mipCount = 1;

		while (mipCount < blurSteps &&
		       Utils::Math::min(mipWidth >> mipCount, mipHeight >> mipCount) > 0u)
		{
			++mipCount;
		}

		bloomMipChain = ResourceManager::createRenderTextureView(mipWidth,
		                                                         mipHeight,
		                                                         FMT::RG11B10F,
		                                                         1,
		                                                         mipCount,
		                                                         false,
		                                                         FMT::RG11B10F,
		                                                         FMT::UNKNOWN,
		                                                         FMT::RG11B10F);

		bloomMipChain->getTexture()->setName(L"Bloom Mip Chain");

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

		bloomCompositeState = getDefaultBuilder().setPS(*bloomComposite).build();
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

		const uint32_t useFinalTentFilterFlag = useFinalTentFilter ? 1u : 0u;

		context->setViewportSimple(bloomMipChain->get2Dimension(0));
		context->setPipelineState(*bloomThresholdDownSampleState);
		context->setRenderTargets({ bloomMipChain->getRTVMip(0) }, {});
		SETCONSTS({
			context->setPSConstants({ inputTexture.getAllSRVIndex() }, co);
			context->setPSConstants(1, &bloomParam.threshold, co);
			context->setPSConstants(1, &bloomParam.softThreshold, co);
			context->setPSConstants(1, &useKarisAverageFlag, co);
			context->setPSConstants(1, &strengthTweak, co);
		});
		context->drawQuad();

		context->setPipelineState(*bloomDownSampleState);

		for (uint32_t i = 0; i + 1 < mipCount; i++)
		{
			context->setViewportSimple(bloomMipChain->get2Dimension(i + 1));
			context->setRenderTargets({ bloomMipChain->getRTVMip(i + 1) }, {});
			SETCONSTS({ context->setPSConstants({ bloomMipChain->getSRVMipIndex(i) }, co); });
			context->drawQuad();
		}

		for (uint32_t i = 0; i + 1 < mipCount; i++)
		{
			const uint32_t level = mipCount - 2 - i;

			context->setViewportSimple(bloomMipChain->get2Dimension(level));
			context->setPipelineState(*bloomUpSampleState);
			context->setRenderTargets({ bloomMipChain->getRTVMip(level) }, {});
			SETCONSTS({
				context->setPSConstants({ bloomMipChain->getSRVMipIndex(level + 1) }, co);
				context->setPSConstants(1, &tentRadius, co);
			});
			context->drawQuad();
		}

		context->setViewportSimple(outputTexture->get2Dimension());
		context->setPipelineState(*bloomCompositeState);
		context->setRenderTargets({ outputTexture->getRTVMip(0) }, {});
		SETCONSTS({
			context->setPSConstants({ inputTexture.getAllSRVIndex(),
			                          bloomMipChain->getSRVMipIndex(0),
			                          lensDirtTexture->getAllSRVIndex() },
			                        co);
			context->setPSConstants(4, &bloomParam, co);
			context->setPSConstants(1, &tentRadius, co);
			context->setPSConstants(1, &useFinalTentFilterFlag, co);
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
		ImGui::Checkbox("Final Tent Filter (9 taps, higher cost)", &useFinalTentFilter);
		ImGui::Checkbox("Karis Average", &useKarisAverage);
		ImGui::SliderFloat("Karis Strength Tweak", &strengthTweak, 0.0f, 1.0f);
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

	void BloomEffect::setStrengthTweak(const float tweak)
	{
		strengthTweak = Utils::Math::saturate(tweak);
	}

	void BloomEffect::setUseFinalTentFilter(const bool enabled)
	{
		useFinalTentFilter = enabled;
	}

	void BloomEffect::setTentRadius(const float radius)
	{
		tentRadius = radius;
	}
}

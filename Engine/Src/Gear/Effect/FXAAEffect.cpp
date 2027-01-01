#include <Gear/Effect/FXAAEffect.h>

#include <CompiledShaders/FXAA/ColorToColorLuma.ps.h>

#include <CompiledShaders/FXAA/FXAA.ps.h>

namespace Gear::Effect
{
	FXAAEffectPtr FXAAEffect::create(ResourceManager& refResManager,
	                                 const uint32_t width,
	                                 const uint32_t height)
	{
		return makeUnique<FXAAEffect>(refResManager, width, height);
	}

	FXAAEffect::FXAAEffect(ResourceManager& refResManager, const uint32_t width, const uint32_t height) :
		EffectBase(refResManager),
		outputTexture(ResourceManager::createGraphicsTexture(width, height, FMT::RGBA16UN, 1, 1, false)),
		colorLumaTexture(
			ResourceManager::createGraphicsTexture(width, height, FMT::RGBA16UN, 1, 1, false)),
		fxaaParam{ 1.0f, 0.75f, 0.166f, 0.0633f }
	{
		colorToColorLumaPS = Shader::create(g_ColorToColorLumaPSBytes, sizeof(g_ColorToColorLumaPSBytes));

		fxaaPS = Shader::create(g_FXAAPSBytes, sizeof(g_FXAAPSBytes));

		colorToColorLumaState =
			PipelineStateBuilder().setDefaultFullScreenState().setPS(*colorToColorLumaPS).build();

		fxaaState = PipelineStateBuilder().setDefaultFullScreenState().setPS(*fxaaPS).build();

		outputTexture->getTexture()->setName(L"FXAA Processed Texture");
	}

	FXAAEffect::~FXAAEffect()
	{
	}

	RenderTextureView* FXAAEffect::process(RenderTextureView& inputTexture) const
	{
		context->beginEvent("FXAAEffect");

		context->setPipelineState(*colorToColorLumaState);

		context->setViewportSimple(colorLumaTexture->get2Dimension());
		context->setPrimitiveTopology(TOPOLOGY::TRIANGLELIST);
		context->setRenderTargets({ colorLumaTexture->getRTVMip(0) });

		SETCONSTS({ context->setPSConstants({ inputTexture.getAllSRVIndex() }, co); });

		context->drawQuad();

		context->setPipelineState(*fxaaState);

		context->setViewportSimple(outputTexture->get2Dimension());
		context->setPrimitiveTopology(TOPOLOGY::TRIANGLELIST);
		context->setRenderTargets({ outputTexture->getRTVMip(0) });

		SETCONSTS({
			context->setPSConstants({ colorLumaTexture->getAllSRVIndex() }, co);

			context->setPSConstants(fxaaParam, co);
		});

		context->drawQuad();

		context->endEvent();

		return outputTexture.get();
	}

	void FXAAEffect::imGuiCall()
	{
		ImGui::Begin("FXAA Effect");
		ImGui::SliderFloat("FXAAQualitySubpix", &fxaaParam.fxaaQualitySubpix, 0.0f, 1.f);
		ImGui::SliderFloat("FXAAQualityEdgeThreshold", &fxaaParam.fxaaQualityEdgeThreshold, 0.0f, 1.f);
		ImGui::SliderFloat("FXAAQualityEdgeThresholdMin", &fxaaParam.fxaaQualityEdgeThresholdMin, 0.0f, 1.f);
		ImGui::End();
	}

	void FXAAEffect::setFXAAQualitySubpix(const float fxaaQualitySubpix)
	{
		fxaaParam.fxaaQualitySubpix = fxaaQualitySubpix;
	}

	void FXAAEffect::setFXAAQualityEdgeThreshold(const float fxaaQualityEdgeThreshold)
	{
		fxaaParam.fxaaQualityEdgeThreshold = fxaaQualityEdgeThreshold;
	}

	void FXAAEffect::setFXAAQualityEdgeThresholdMin(const float fxaaQualityEdgeThresholdMin)
	{
		fxaaParam.fxaaQualityEdgeThresholdMin = fxaaQualityEdgeThresholdMin;
	}
}

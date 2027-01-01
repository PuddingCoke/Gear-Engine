#include <Gear/Effect/DissipationEffect.h>

#include <CompiledShaders/Dissipation/Dissipation.cs.h>

#include <CompiledShaders/Dissipation/Dissipation.ps.h>

namespace Gear::Effect
{
	DissipationEffectPtr DissipationEffect::create(ResourceManager& refResManager,
	                                               const uint32_t width,
	                                               const uint32_t height)
	{
		return makeUnique<DissipationEffect>(refResManager, width, height);
	}

	DissipationEffect::DissipationEffect(ResourceManager& refResManager,
	                                     const uint32_t,
	                                     const uint32_t) :
		EffectBase(refResManager), dissipationParam{ 1.f, 4u }
	{
		dissipationCSState =
			PipelineStateBuilder::build(Shader::create(g_DissipationCSBytes, sizeof(g_DissipationCSBytes)));

		dissipationPS = Shader::create(g_DissipationPSBytes, sizeof(g_DissipationPSBytes));

		dissipationPSState = PipelineStateBuilder().setDefaultFullScreenState().setPS(*dissipationPS).build();
	}

	DissipationEffect::~DissipationEffect()
	{
	}

	void DissipationEffect::process(RenderTextureView& inOutTexture) const
	{
		context->beginEvent("DissipationEffect");

		if (!inOutTexture.hasUAV())
		{
			THROWLOG(LOGERROR() << "找不到可用的UAV");
		}

		const DXGI_FORMAT uavFormat = inOutTexture.getUAVFormat();

		switch (uavFormat)
		{
		case FMT::R8UN:
		case FMT::R16UN:
		case FMT::R16F:
		case FMT::R32F:
		case FMT::RG8UN:
		case FMT::RG16UN:
		case FMT::RG16F:
		case FMT::RG32F:
		case FMT::RGBA8UN:
		case FMT::RGBA16UN:
		case FMT::RGBA16F:
		case FMT::RGBA32F:
			break;
		default:
			THROWLOG(LOGERROR() << "不支持的纹理格式" << TOSTRING(uavFormat));
		}

		const uint32_t numChannels = FMT::getNumChannels(uavFormat);

		DissipationParam param = dissipationParam;

		param.numChannels = numChannels;

		context->setPipelineState(*dissipationCSState);

		SETCONSTS({
			context->setCSConstants({ inOutTexture.getUAVMipIndex(0) }, co);

			context->setCSConstants(param, co);
		});

		context->dispatchDim(inOutTexture.get3Dimension());

		context->endEvent();
	}

	void DissipationEffect::process(RenderTextureView& inputTexture, RenderTextureView& outputTexture) const
	{
		context->beginEvent("DissipationEffect");

		if (!outputTexture.hasRTV())
		{
			THROWLOG(LOGERROR() << "找不到可用的RTV");
		}

		context->setPipelineState(*dissipationPSState);

		context->setViewportSimple(outputTexture.get2Dimension());

		context->setPrimitiveTopology(TOPOLOGY::TRIANGLELIST);

		context->setRenderTargets({ outputTexture.getRTVMip(0) }, {});

		const float dissipationSpeed = dissipationParam.dissipationSpeed;

		SETCONSTS({
			context->setPSConstants({ inputTexture.getAllSRVIndex() }, co);

			context->setPSConstants(1, &dissipationSpeed, co);
		});

		context->drawQuad();

		context->endEvent();
	}

	void DissipationEffect::imGuiCall()
	{
		imGuiCall("Dissipation Effect");
	}

	void DissipationEffect::imGuiCall(const char* const windowName)
	{
		ImGui::Begin(windowName);
		ImGui::SliderFloat("Dissipation Speed", &dissipationParam.dissipationSpeed, 0.f, 10.f);
		ImGui::End();
	}

	void DissipationEffect::setDissipationSpeed(const float dissipationSpeed)
	{
		dissipationParam.dissipationSpeed = dissipationSpeed;
	}
}

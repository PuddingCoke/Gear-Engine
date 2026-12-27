#include <Gear/Effect/DissipationEffect.h>

#include <CompiledShaders/Dissipation/DissipationFloatCS.h>

#include <CompiledShaders/Dissipation/DissipationFloat2CS.h>

#include <CompiledShaders/Dissipation/DissipationFloat4CS.h>

namespace Gear::Effect
{
	DissipationEffectPtr DissipationEffect::create(ResourceManager& refResManager,
	                                               const uint32_t width,
	                                               const uint32_t height)
	{
		return makeUnique<DissipationEffect>(refResManager, width, height);
	}

	DissipationEffect::DissipationEffect(ResourceManager& refResManager,
	                                     const uint32_t width,
	                                     const uint32_t height) :
		EffectBase(refResManager, width, height),
		dissipationParam{ 1.f },
		dissipationFloatState(PipelineStateBuilder::build(
			Shader::create(g_DissipationFloatCSBytes, sizeof(g_DissipationFloatCSBytes)))),
		dissipationFloat2State(PipelineStateBuilder::build(
			Shader::create(g_DissipationFloat2CSBytes, sizeof(g_DissipationFloat2CSBytes)))),
		dissipationFloat4State(PipelineStateBuilder::build(
			Shader::create(g_DissipationFloat4CSBytes, sizeof(g_DissipationFloat4CSBytes))))
	{
	}

	DissipationEffect::~DissipationEffect()
	{
	}

	void DissipationEffect::process(RenderTextureView& inOutTexture) const
	{
		const DXGI_FORMAT format = inOutTexture.getTexture()->getFormat();

		ComputeState* state = nullptr;

		switch (format)
		{
		case FMT::R8UN:
		case FMT::R16UN:
		case FMT::R16F:
		case FMT::R32F:
			state = dissipationFloatState.get();
			break;
		case FMT::RG8UN:
		case FMT::RG16UN:
		case FMT::RG16F:
		case FMT::RG32F:
			state = dissipationFloat2State.get();
			break;
		case FMT::RGBA8UN:
		case FMT::RGBA16UN:
		case FMT::RGBA16F:
		case FMT::RGBA32F:
			state = dissipationFloat4State.get();
			break;
		default:
			THROWLOG(LOGERROR() << "不支持的纹理格式" << TOSTRING(format));
		}

		context->setPipelineState(*state);

		SETCONSTS({
			context->setCSConstants({ inOutTexture.getUAVMipIndex(0) }, co);

			context->setCSConstants(dissipationParam, co);
		});

		context->dispatchDim(inOutTexture.get3Dimension());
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

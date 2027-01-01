#include <Gear/Effect/HBAOPlusEffect.h>

#include <Gear/Core/MainCamera.h>

#include <Gear/Core/RenderEngine.h>

#include <Gear/Core/D3D12Core/CommandQueue.h>

namespace Gear::Effect
{
	HBAOPlusEffectPtr HBAOPlusEffect::create(ResourceManager& refResManager,
	                                         const uint32_t width,
	                                         const uint32_t height)
	{
		return makeUnique<HBAOPlusEffect>(refResManager, width, height);
	}

	HBAOPlusEffect::HBAOPlusEffect(ResourceManager& refResManager,
	                               const uint32_t width,
	                               const uint32_t height) :
		EffectBase(refResManager),
		outputTexture(ResourceManager::createGraphicsTexture(width, height, FMT::R32F, 1, 1, false)),
		aoParameters{}
	{
		GFSDK_SSAO_CustomHeap customHeap;

		customHeap.new_ = ::operator new;

		customHeap.delete_ = ::operator delete;

		globalResourceHeapHandle = GlobalDescriptorHeap::getResourceHeap()->allocContiguousDescriptor(
			GFSDK_SSAO_NUM_DESCRIPTORS_CBV_SRV_UAV_HEAP_D3D12);

		rtvHeapHandle = GlobalDescriptorHeap::getRenderTargetHeap()->allocContiguousDescriptor(
			GFSDK_SSAO_NUM_DESCRIPTORS_RTV_HEAP_D3D12);

		GFSDK_SSAO_DescriptorHeaps_D3D12 descriptorHeaps;

		descriptorHeaps.CBV_SRV_UAV.pDescHeap = globalResourceHeapHandle->getDescriptorHeap()->get();

		descriptorHeaps.CBV_SRV_UAV.BaseIndex = globalResourceHeapHandle->getCurrentIndex();

		descriptorHeaps.RTV.pDescHeap = rtvHeapHandle->getDescriptorHeap()->get();

		descriptorHeaps.RTV.BaseIndex = rtvHeapHandle->getCurrentIndex();

		GFSDK_SSAO_Status status = GFSDK_SSAO_CreateContext_D3D12(
			GraphicsDevice::get(), 1, descriptorHeaps, &aoContext, &customHeap);

		if (status == GFSDK_SSAO_OK)
		{
			LOGENGINE() << "初始化" << COLORIZESTRUCT(HBAOPlusEffect);
		}
		else
		{
			THROWLOG(LOGERROR() << "初始化" << TOSTRING(HBAOPlusEffect)
			                    << "失败, 失败码 : " << static_cast<uint32_t>(status));
		}

		aoParameters.Radius = 2.f;
		aoParameters.Bias = 0.2f;
		aoParameters.PowerExponent = 2.f;
		aoParameters.Blur.Enable = true;
		aoParameters.Blur.Sharpness = 32.f;
		aoParameters.Blur.Radius = GFSDK_SSAO_BLUR_RADIUS_4;
		aoParameters.DepthStorage = GFSDK_SSAO_FP32_VIEW_DEPTHS;
		aoParameters.EnableDualLayerAO = false;

		outputTexture->getTexture()->setName(L"AO Texture");
	}

	HBAOPlusEffect::~HBAOPlusEffect()
	{
		if (aoContext)
			aoContext->Release();
	}

	void HBAOPlusEffect::imGuiCall()
	{
		ImGui::Begin("HBAOPlusEffect");
		ImGui::SliderFloat("AO Radius", &aoParameters.Radius, 0.f, 16.f);
		ImGui::SliderFloat("AO Bias", &aoParameters.Bias, 0.f, 1.f);
		ImGui::SliderFloat("AO Power Exponent", &aoParameters.PowerExponent, 0.f, 16.f);
		ImGui::SliderFloat("AO Blur Sharpness", &aoParameters.Blur.Sharpness, 0.f, 64.f);
		ImGui::End();
	}

	RenderTextureView* HBAOPlusEffect::process(DepthTextureView& depthTexture, RenderTextureView& gNormal)
	{
		context->beginEvent("HBAOPlusEffect");

		context->pushCustomGraphicsCommand(
			makeLambdaCommand([&depthTexture,
		                       &gNormal,
		                       outputTexture = this->outputTexture.get(),
		                       aoParameters = this->aoParameters,
		                       aoContext = this->aoContext](GraphicsCommandExecuter& executer)
		{
			GFSDK_SSAO_InputData_D3D12 inputData = {};

			const DirectX::XMMATRIX projMatrix = MainCamera::getProj();

			const DirectX::XMMATRIX viewMatrix = MainCamera::getView();

			inputData.DepthData.DepthTextureType = GFSDK_SSAO_HARDWARE_DEPTHS;
			inputData.DepthData.FullResDepthTextureSRV.pResource = depthTexture.getTexture()->getResource();
			inputData.DepthData.FullResDepthTextureSRV.GpuHandle = depthTexture.getDepthMipGPUHandle(0).ptr;
			inputData.DepthData.ProjectionMatrix.Data =
				GFSDK_SSAO_Float4x4((const GFSDK_SSAO_FLOAT*)&projMatrix);
			inputData.DepthData.ProjectionMatrix.Layout = GFSDK_SSAO_ROW_MAJOR_ORDER;
			inputData.DepthData.MetersToViewSpaceUnits = 1.f;

			inputData.NormalData.Enable = true;
			inputData.NormalData.FullResNormalTextureSRV.pResource = gNormal.getTexture()->getResource();
			inputData.NormalData.FullResNormalTextureSRV.GpuHandle = gNormal.getSRVMipGPUHandle(0).ptr;
			inputData.NormalData.WorldToViewMatrix.Data =
				GFSDK_SSAO_Float4x4((const GFSDK_SSAO_FLOAT*)&viewMatrix);
			inputData.NormalData.WorldToViewMatrix.Layout = GFSDK_SSAO_ROW_MAJOR_ORDER;

			GFSDK_SSAO_RenderMask renderMask = GFSDK_SSAO_RENDER_AO;

			GFSDK_SSAO_Output_D3D12 output;

			GFSDK_SSAO_RenderTargetView_D3D12 rtv{};

			auto renderTargetDesc = outputTexture->getRTVMip(0);

			rtv.pResource = outputTexture->getTexture()->getResource();

			rtv.CpuHandle = renderTargetDesc.rtvHandle.ptr;

			output.pRenderTargetView = &rtv;

			// Renders SSAO.
			//
			// Remarks:
			//    * Allocates internal D3D render targets on first use, and re-allocates them when the viewport dimensions change.
			//    * Setting RenderMask = GFSDK_SSAO_RENDER_DEBUG_NORMAL_Z can be useful to visualize the normals used for the AO rendering.
			//    * The input depth & normal textures are assumed to have state D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE.
			//    * The output AO render target is assumed to have state D3D12_RESOURCE_STATE_RENDER_TARGET.

			GraphicsCommandList* const commandList = executer.getCommandList();

			commandList->trackAndSetResourceState(
				depthTexture.getTexture(), 0, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);

			commandList->trackAndSetResourceState(
				gNormal.getTexture(), 0, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);

			commandList->trackAndSetResourceState(
				outputTexture->getTexture(), 0, D3D12_RESOURCE_STATE_RENDER_TARGET);

			commandList->flushResourceBarriers();

			const GFSDK_SSAO_Status status = aoContext->RenderAO(RenderEngine::getCommandQueue()->get(),
			                                                     commandList->get(),
			                                                     inputData,
			                                                     aoParameters,
			                                                     output,
			                                                     renderMask);

			if (status != GFSDK_SSAO_OK)
			{
				THROWLOG(LOGERROR() << TOSTRING(aoContext->RenderAO) << "调用失败, 失败码"
				                    << static_cast<uint32_t>(status));
			}

			//第三方库使用完需要重置已追踪状态
			executer.resetThirdPartyStates();
		}));

		context->endEvent();

		return outputTexture.get();
	}
}

#pragma once

#include <Gear/Core/RenderTask.h>

#include <Gear/DevEssential.h>

#include <Gear/Gear2D/PrimitiveBatch.h>

#include "Cardioid.h"

using namespace Gear::Core::Gear2D;

class MyRenderTask : public RenderTask
{
public:

	MyRenderTask() :
		batch(makeUnique<PrimitiveBatch>(context)),
		cardioid(400.f,
	             Math::pi / 2.f,
	             DirectX::XMFLOAT2(Graphics::getWidth() / 2.f, Graphics::getHeight() / 2.f),
	             360),
		d1(0),
		hue(0.f),
		frameCount(0),
		timer(0.004f)
	{
		msaaSampleLevel = D3D12Core::SAMPLE::getMaxSampleLevel();

		const uint32_t msaaSampleQuality = D3D12Core::SAMPLE::getMaxSampleQuality();

		accumulationTexture = ResourceManager::createMultisampledRenderTextureView(Graphics::getWidth(),
		                                                                           Graphics::getHeight(),
		                                                                           FMT::RGBA8UN,
		                                                                           1,
		                                                                           msaaSampleLevel,
		                                                                           false,
		                                                                           FMT::RGBA8UN,
		                                                                           msaaSampleQuality,
		                                                                           DirectX::Colors::Black);

		resolveTexture = ResourceManager::createGraphicsTexture(
			Graphics::getWidth(), Graphics::getHeight(), FMT::RGBA8UN, 1, 1, false, DirectX::Colors::Black);

		accumulationTexture->getTexture()->setName(L"TimeTableCardioid MSAA Render Texture");

		resolveTexture->getTexture()->setName(L"TimeTableCardioid Resolved Texture");
	}

	~MyRenderTask()
	{
	}

	void imGuiCall() override
	{
		ImGui::Begin("Batch Testing");
		ImGui::SliderFloat("circle width", &circleWidth, 0.1f, 100.f);
		ImGui::Text("MSAA: %ux", static_cast<unsigned>(1u << msaaSampleLevel));
		ImGui::End();
	}

	float circleWidth = 10.f;

protected:

	void recordCommand() override
	{
		const float dt = Graphics::getDeltaTime();

		while (timer.update(dt))
		{
			d1 += 50ULL;
		}

		context->setRenderTargets({ accumulationTexture->getRTVMip(0) }, {});

		context->setViewportSimple(accumulationTexture->get2Dimension());

		context->clearRenderTarget(accumulationTexture->getRTVMip(0), DirectX::Colors::Black);

		Color color = Color::hsvToRgb({ hue, 1.f, 1.f });

		batch->beginFrame();

		batch->setBlendState(PipelineStateHelper::blendAddtive);

		batch->drawCircle(cardioid.center.x,
		                  cardioid.center.y,
		                  cardioid.radius + circleWidth / 2.f,
		                  circleWidth,
		                  color.r / 2.f,
		                  color.g / 2.f,
		                  color.b / 2.f,
		                  1.f);

		for (size_t i = 0; i < cardioid.points.size(); i++)
		{
			color = Color::hsvToRgb(
				{ static_cast<float>(i) / static_cast<float>(cardioid.points.size()), 1.f, 1.f });

			const size_t targetIndex = static_cast<size_t>(i * d1 / d2) % cardioid.points.size();

			batch->drawLine(cardioid.points[i].x,
			                cardioid.points[i].y,
			                cardioid.points[targetIndex].x,
			                cardioid.points[targetIndex].y,
			                2.f,
			                color.r / 2.f,
			                color.g / 2.f,
			                color.b / 2.f,
			                1.f);
		}

		batch->flush();

		context->resolveSubresource(resolveTexture->getResolveDesc(0u),
		                            accumulationTexture->getResolveDesc(0u));

		blit(*resolveTexture);

		batch->endFrame();

		if (frameCount++ == frameLimit)
		{
			hue += 1.f / 360.f;

			frameCount = 0;
		}
	}

private:

	static constexpr size_t d2 = 10000;

	static constexpr int frameLimit = 6;

	UniquePtr<PrimitiveBatch> batch;

	RenderTextureViewPtr accumulationTexture;

	RenderTextureViewPtr resolveTexture;

	uint32_t msaaSampleLevel = 0u;

	Cardioid cardioid;

	size_t d1;

	float hue;

	int frameCount;

	Timer timer;
};

#pragma once

#include <Gear/Core/RenderTask.h>

#include <Gear/DevEssential.h>

#include <Gear/Gear2D/PrimitiveBatch.h>

#include <cmath>

#include <list>

#include "Objects.h"

using namespace Gear::Core::Gear2D;

class MyRenderTask : public RenderTask
{
public:

	MyRenderTask() :
		batch(makeUnique<PrimitiveBatch>(context)),
		sceneTexture(ResourceManager::createGraphicsTexture(Graphics::getWidth(),
		                                                    Graphics::getHeight(),
		                                                    FMT::RGBA16F,
		                                                    1,
		                                                    1,
		                                                    false,
		                                                    DirectX::Colors::Black)),
		accumulationTexture(ResourceManager::createRenderTextureView(
			Graphics::getWidth(), Graphics::getHeight(), FMT::RGBA16F, 1, 1, false)),
		dissipationEffect(
			DissipationEffect::create(*resManager, Graphics::getWidth(), Graphics::getHeight())),
		currentSkyColor{ 0.f, 0.f, 0.f, 1.f },
		targetSkyColor{ 0.f, 0.f, 0.f, 1.f },
		speed(0.f),
		accumulationInitialized(false)
	{
		Star::active = &starActive;

		Star::pool = &starPool;

		Spark::active = &sparkActive;

		Spark::pool = &sparkPool;

		additiveBlitState = PipelineStateBuilder()
		                         .setDefaultFullScreenState()
		                         .setBlendState(PipelineStateHelper::blendAddtive)
		                         .setPS(*GlobalShader::getFullScreenPS())
		                         .build();

		dissipationEffect->setDissipationSpeed(3.f);

		sceneTexture->getTexture()->setName(L"Fireworks Scene Texture");

		accumulationTexture->getTexture()->setName(L"Fireworks Accumulation Texture");
	}

	~MyRenderTask()
	{
		for (Star* const star : starActive)
		{
			if (star->shell)
			{
				delete star->shell;
			}

			delete star;
		}

		for (Star* const star : starPool)
		{
			delete star;
		}

		for (Spark* const spark : sparkActive)
		{
			delete spark;
		}

		for (Spark* const spark : sparkPool)
		{
			delete spark;
		}

		Star::active = nullptr;

		Star::pool = nullptr;

		Spark::active = nullptr;

		Spark::pool = nullptr;
	}

	void imGuiCall() override
	{
		dissipationEffect->imGuiCall();
	}

protected:

	void recordCommand() override
	{
		const float dt = Graphics::getDeltaTime();

		const float scaledDT = dt * 1.5f;

		speed = 1000.f / 16.6667f * scaledDT;

		if (Mouse::getOnLeftDown())
		{
			(new Shell(getShellConfig(ShellType::random)))->launch(Mouse::getX(), Mouse::getY());
		}

		updateParticles(scaledDT);

		updateSkyColor();

		bool hasVisiblePrimitives = !sparkActive.empty();

		if (!hasVisiblePrimitives)
		{
			for (Star* const star : starActive)
			{
				if (!(star->color == Fireworks::Invisible) && star->visible)
				{
					hasVisiblePrimitives = true;

					break;
				}
			}
		}

		if (hasVisiblePrimitives)
		{
			context->clearRenderTarget(sceneTexture->getRTVMip(0), DirectX::Colors::Black);

			context->setViewportSimple(Graphics::getWidth(), Graphics::getHeight());

			context->setRenderTargets({ sceneTexture->getRTVMip(0) }, {});

			batch->beginFrame();

			for (Star* const star : starActive)
			{
				if (!(star->color == Fireworks::Invisible) && star->visible)
				{
					batch->drawRoundCapLine(star->preX,
					                        star->preY,
					                        star->x,
					                        star->y,
					                        Star::drawWidth,
					                        star->color.r,
					                        star->color.g,
					                        star->color.b,
					                        star->color.a);

					batch->drawLine(star->x - star->speedX * 1.6f,
					                star->y - star->speedY * 1.6f,
					                star->x,
					                star->y,
					                1.f,
					                1.f,
					                1.f,
					                1.f,
					                star->color.a);
				}
			}

			for (Spark* const spark : sparkActive)
			{
				batch->drawLine(spark->preX,
				                spark->preY,
				                spark->x,
				                spark->y,
				                1.f,
				                spark->color.r,
				                spark->color.g,
				                spark->color.b,
				                spark->color.a);
			}

			batch->flush();

			batch->endFrame();

			if (!accumulationInitialized)
			{
				context->clearRenderTarget(accumulationTexture->getRTVMip(0),
				                           DirectX::Colors::Black);

				accumulationInitialized = true;
			}

			additiveComposite(*sceneTexture, *accumulationTexture);
		}
		else if (!accumulationInitialized)
		{
			context->clearRenderTarget(accumulationTexture->getRTVMip(0), DirectX::Colors::Black);

			accumulationInitialized = true;
		}

		dissipationEffect->process(*accumulationTexture);

		context->clearDefRenderTarget(currentSkyColor);

		additiveCompositeToBackBuffer(*accumulationTexture);
	}

private:

	void updateParticles(const float scaledDT)
	{
		const float starDrag = 1.f - (1.f - Star::airDrag) * speed;

		const float starDragHeavy = 1.f - (1.f - Star::airDragHeavy) * speed;

		const float sparkDrag = 1.f - (1.f - Spark::airDrag) * speed;

		const float gAcc = scaledDT * GRAVITY;

		for (std::list<Star*>::iterator it = Star::active->begin(); it != Star::active->end();)
		{
			Star* const star = *it;

			star->life -= scaledDT;

			if (star->life <= 0)
			{
				Star::active->erase(it++);

				Star::returnInstance(star);
			}
			else
			{
				const float burnRate = powf(star->life / star->fullLife, 0.5f);

				const float burnRateInverse = 1.f - burnRate;

				star->preX = star->x;

				star->preY = star->y;

				star->x += star->speedX * speed;

				star->y += star->speedY * speed;

				if (!star->heavy)
				{
					star->speedX *= starDrag;

					star->speedY *= starDrag;
				}
				else
				{
					star->speedX *= starDragHeavy;

					star->speedY *= starDragHeavy;
				}

				star->speedY -= gAcc;

				if (star->spinRadius)
				{
					star->spinAngle += star->spinSpeed * speed;

					star->x += sinf(star->spinAngle) * star->spinRadius * speed;

					star->y += cosf(star->spinAngle) * star->spinRadius * speed;
				}

				if (star->sparkFreq)
				{
					star->sparkTimer -= scaledDT;

					while (star->sparkTimer < 0)
					{
						star->sparkTimer +=
							star->sparkFreq * 0.75f + star->sparkFreq * burnRateInverse * 4.f;

						Spark::add(star->x,
						           star->y,
						           star->sparkColor,
						           Random::genFloat() * Math::twoPi,
						           Random::genFloat() * star->sparkSpeed * burnRate,
						           star->sparkLife * 0.8f +
						               Random::genFloat() * star->sparkLifeVariation * star->sparkLife);
					}
				}

				if (star->life < star->transitionTime)
				{
					if (star->haveSecondColor && !star->colorChanged)
					{
						star->colorChanged = true;

						star->color = star->secondColor;

						if (star->color == Fireworks::Invisible)
						{
							star->sparkFreq = 0;
						}
					}

					if (star->strobe)
					{
						star->visible = ((int)floorf(star->life / star->strobeFreq) % 3 == 0);
					}
				}

				it++;
			}
		}

		for (std::list<Spark*>::iterator it = Spark::active->begin(); it != Spark::active->end();)
		{
			Spark* const spark = *it;

			spark->life -= scaledDT;

			if (spark->life <= 0)
			{
				Spark::active->erase(it++);

				Spark::returnInstance(spark);
			}
			else
			{
				spark->preX = spark->x;

				spark->preY = spark->y;

				spark->x += spark->speedX * speed;

				spark->y += spark->speedY * speed;

				spark->speedX *= sparkDrag;

				spark->speedY *= sparkDrag;

				spark->speedY -= gAcc;

				it++;
			}
		}
	}

	void updateSkyColor()
	{
		const float maxSkySaturation = 30.f / 255.f;

		const int maxStarCount = 500;

		int totalStarCount = 0;

		targetSkyColor.r = 0.f;

		targetSkyColor.g = 0.f;

		targetSkyColor.b = 0.f;

		for (Star* const star : starActive)
		{
			totalStarCount++;

			targetSkyColor.r += star->color.r;

			targetSkyColor.g += star->color.g;

			targetSkyColor.b += star->color.b;
		}

		const float intensity = powf(fminf(1.f, static_cast<float>(totalStarCount) / maxStarCount), 0.3f);

		float maxColorComponent = 1.f / 255.f;

		if (targetSkyColor.r > maxColorComponent)
		{
			maxColorComponent = targetSkyColor.r;
		}

		if (targetSkyColor.g > maxColorComponent)
		{
			maxColorComponent = targetSkyColor.g;
		}

		if (targetSkyColor.b > maxColorComponent)
		{
			maxColorComponent = targetSkyColor.b;
		}

		targetSkyColor.r = targetSkyColor.r / maxColorComponent * maxSkySaturation * intensity;

		targetSkyColor.g = targetSkyColor.g / maxColorComponent * maxSkySaturation * intensity;

		targetSkyColor.b = targetSkyColor.b / maxColorComponent * maxSkySaturation * intensity;

		const float colorChange = 10.f;

		currentSkyColor.r += (targetSkyColor.r - currentSkyColor.r) / colorChange * speed;

		currentSkyColor.g += (targetSkyColor.g - currentSkyColor.g) / colorChange * speed;

		currentSkyColor.b += (targetSkyColor.b - currentSkyColor.b) / colorChange * speed;
	}

	void additiveComposite(RenderTextureView& sourceTexture, RenderTextureView& targetTexture)
	{
		context->setPipelineState(*additiveBlitState);

		context->setViewportSimple(targetTexture.get2Dimension());

		context->setPrimitiveTopology(TOPOLOGY::TRIANGLELIST);

		context->setRenderTargets({ targetTexture.getRTVMip(0) }, {});

		SETCONSTS({ context->setPSConstants({ sourceTexture.getAllSRVIndex() }, co); });

		context->drawQuad();
	}

	void additiveCompositeToBackBuffer(RenderTextureView& sourceTexture)
	{
		context->setPipelineState(*additiveBlitState);

		context->setDefRenderTarget();

		context->setViewportSimple(Graphics::getWidth(), Graphics::getHeight());

		context->setPrimitiveTopology(TOPOLOGY::TRIANGLELIST);

		SETCONSTS({ context->setPSConstants({ sourceTexture.getAllSRVIndex() }, co); });

		context->drawQuad();
	}

	const float GRAVITY = 0.9f;

	UniquePtr<PrimitiveBatch> batch;

	RenderTextureViewPtr sceneTexture;

	RenderTextureViewPtr accumulationTexture;

	DissipationEffectPtr dissipationEffect;

	GraphicsStatePtr additiveBlitState;

	Color currentSkyColor;

	Color targetSkyColor;

	float speed;

	bool accumulationInitialized;

	std::list<Star*> starActive;

	std::list<Star*> starPool;

	std::list<Spark*> sparkActive;

	std::list<Spark*> sparkPool;
};

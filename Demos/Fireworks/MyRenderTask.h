#pragma once

#include <Gear/Core/RenderTask.h>

#include <Gear/DevEssential.h>

#include <Gear/Gear2D/PrimitiveBatch.h>

#include <cmath>

#include <list>

#include "Objects.h"

using namespace Gear::Core::Gear2D;

namespace
{
	constexpr D3D12_BLEND_DESC trailLightenBlend = { false,
		                                             false,
		                                             { true,
		                                               false,
		                                               D3D12_BLEND_ONE,
		                                               D3D12_BLEND_ONE,
		                                               D3D12_BLEND_OP_MAX,
		                                               D3D12_BLEND_ONE,
		                                               D3D12_BLEND_ONE,
		                                               D3D12_BLEND_OP_MAX,
		                                               D3D12_LOGIC_OP_NOOP,
		                                               D3D12_COLOR_WRITE_ENABLE_ALL } };
}

class MyRenderTask : public RenderTask
{
public:

	MyRenderTask() :
		batch(makeUnique<PrimitiveBatch>(context)),
		currentSkyColor{ 0.f, 0.f, 0.f, 1.f },
		targetSkyColor{ 0.f, 0.f, 0.f, 1.f },
		speed(0.f),
		accumulationInitialized(false)
	{
		msaaSampleLevel = D3D12Core::SAMPLE::getMaxSampleLevel();

		const uint32_t msaaSampleQuality = D3D12Core::SAMPLE::getMaxSampleQuality();

		accumulationTexture = ResourceManager::createMultisampledRenderTextureView(
			Graphics::getWidth(),
			Graphics::getHeight(),
			FMT::RGBA16F,
			1,
			msaaSampleLevel,
			false,
			FMT::RGBA16F,
			msaaSampleQuality,
			DirectX::Colors::Black);

		resolveTexture = ResourceManager::createGraphicsTexture(
			Graphics::getWidth(),
			Graphics::getHeight(),
			FMT::RGBA16F,
			1,
			1,
			false,
			DirectX::Colors::Black);

		Star::active = &starActive;

		Star::pool = &starPool;

		Spark::active = &sparkActive;

		Spark::pool = &sparkPool;

		additiveBlitState = PipelineStateBuilder()
		                         .setDefaultFullScreenState()
		                         .setBlendState(PipelineStateHelper::blendAddtive)
		                         .setPS(*GlobalShader::getFullScreenPS())
		                         .build();

		trailFadePS = Shader::create(L"TrailFadePS.cso");

		trailFadeState = PipelineStateBuilder()
		                     .setDefaultFullScreenState()
		                     .setBlendState(PipelineStateHelper::blendDefault)
		                     .setPS(*trailFadePS)
		                     .build();

		burstFlashPS = Shader::create(L"BurstFlashPS.cso");

		burstFlashState = PipelineStateBuilder()
		                      .setDefaultFullScreenState()
		                      .setBlendState(PipelineStateHelper::blendDefault)
		                      .setPS(*burstFlashPS)
		                      .build();

		accumulationTexture->getTexture()->setName(L"Fireworks MSAA Accumulation Texture");

		resolveTexture->getTexture()->setName(L"Fireworks Resolved Texture");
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

		burstFlashes.clear();
	}

	void imGuiCall() override
	{
		ImGui::Begin("Fireworks");

		if (ImGui::Checkbox("Auto Launch", &autoLaunch) && autoLaunch)
		{
			autoLaunchTime = 0.f;
		}

		if (ImGui::Checkbox("Finale Mode", &finale))
		{
			currentFinaleCount = 0;
			autoLaunchTime = 0.f;
		}

		static const char* const sequenceNames[] = { "Original Random",
			                                         "Random Shell",
			                                         "Random Fast Shell",
			                                         "Two Random",
			                                         "Triple",
			                                         "Pyramid",
			                                         "Small Barrage" };

		if (ImGui::Combo("Sequence",
		                 &autoSequenceMode,
		                 sequenceNames,
		                 static_cast<int>(sizeof(sequenceNames) / sizeof(sequenceNames[0]))))
		{
			autoLaunchTime = 0.f;
		}

		ImGui::SliderFloat("Sequence Delay Scale", &autoLaunchDelayScale, 0.25f, 3.f, "%.2f");

		ImGui::SliderFloat("Shell Size", &ShellConfiguration::globalShellSize, 0.f, 5.f, "%.2f");

		ImGui::SliderInt("Finale Count", &finaleCount, 1, 64);

		ImGui::SliderFloat("Finale Interval", &finaleInterval, 0.05f, 1.f, "%.2fs");

		ImGui::Text("Pending Launches: %d", static_cast<int>(pendingLaunches.size()));

		ImGui::Text("MSAA: %ux", static_cast<unsigned>(1u << msaaSampleLevel));

		ImGui::End();
	}

protected:

	void recordCommand() override
	{
		const float timeStep = Graphics::getDeltaTime();

		speed = 60.f * timeStep;

		elapsedTime += timeStep;

		updateAutoLaunch(timeStep);

		if (Mouse::getOnLeftDown())
		{
			(new Shell(getShellConfig(ShellType::random)))
				->launch(Mouse::getX() / static_cast<float>(Graphics::getWidth()),
				         Mouse::getY() / static_cast<float>(Graphics::getHeight()));
		}

		updateParticles(timeStep);

		updateSkyColor();

		bool hasVisibleStars = false;

		for (Star* const star : starActive)
		{
			if (!(star->color == Fireworks::Invisible) && star->visible)
			{
				hasVisibleStars = true;

				break;
			}
		}

		const bool hasVisiblePrimitives = !sparkActive.empty() || hasVisibleStars;

		if (!accumulationInitialized)
		{
			context->clearRenderTarget(accumulationTexture->getRTVMip(0), DirectX::Colors::Black);

			accumulationInitialized = true;
		}

		fadeAccumulation(fminf(1.f, 0.175f * speed));

		drawBurstFlashes();

		if (hasVisiblePrimitives)
		{
			context->setViewportSimple(Graphics::getWidth(), Graphics::getHeight());

			context->setRenderTargets({ accumulationTexture->getRTVMip(0) }, {});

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
				}
			}

			for (Spark* const spark : sparkActive)
			{
				batch->drawLine(spark->preX,
				                spark->preY,
				                spark->x,
				                spark->y,
				                0.75f,
				                spark->color.r,
				                spark->color.g,
				                spark->color.b,
				                spark->color.a);
			}

			batch->setBlendState(trailLightenBlend);

			batch->flush();
		}

		context->clearDefRenderTarget(currentSkyColor);

		context->resolveSubresource(resolveTexture->getResolveDesc(0u),
		                            accumulationTexture->getResolveDesc(0u));

		additiveCompositeToBackBuffer(*resolveTexture);

		if (hasVisibleStars)
		{
			context->setDefRenderTarget();

			context->setViewportSimple(Graphics::getWidth(), Graphics::getHeight());

			for (Star* const star : starActive)
			{
				if (!(star->color == Fireworks::Invisible) && star->visible)
				{
					batch->drawLine(star->x - star->speedX * 1.6f,
					                star->y - star->speedY * 1.6f,
					                star->x,
					                star->y,
					                1.f,
					                1.f,
					                1.f,
					                1.f,
					                1.f);
				}
			}

			batch->setBlendState(PipelineStateHelper::blendDefault);

			batch->flush();
		}

		if (hasVisiblePrimitives)
		{
			batch->endFrame();
		}
	}

private:

	struct PendingLaunch
	{
		float remaining;
		ShellConfiguration config;
		float x;
		float y;
	};

	struct LaunchSize
	{
		float size;
		float x;
		float height;
	};

	static float fitShellPositionInBoundsH(const float position)
	{
		const float edge = 0.18f;
		return (1.f - edge * 2.f) * position + edge;
	}

	static float fitShellPositionInBoundsV(const float position)
	{
		return position * 0.75f;
	}

	LaunchSize getRandomShellSize() const
	{
		const float baseSize = ShellConfiguration::globalShellSize;
		const float maxVariance = fminf(2.5f, baseSize);
		const float variance = Random::genFloat() * maxVariance;
		const float size = baseSize - variance;
		const float height = maxVariance == 0.f ? Random::genFloat() : 1.f - (variance / maxVariance);
		const float centerOffset = Random::genFloat() * (1.f - height * 0.65f) * 0.5f;
		const float x = Random::genFloat() < 0.5f ? 0.5f - centerOffset : 0.5f + centerOffset;
		return { size, fitShellPositionInBoundsH(x), fitShellPositionInBoundsV(height) };
	}

	ShellType randomShellType() const
	{
		if (Random::genFloat() < 0.5f)
		{
			return ShellType::crysanthemumShell;
		}
		return static_cast<ShellType>(static_cast<int>(Random::genFloat() * 11.f) + 1);
	}

	ShellType randomFastShellType() const
	{
		ShellType type;
		do
		{
			type = randomShellType();
		} while (type == ShellType::fallingLeavesShell || type == ShellType::floralShell ||
		         type == ShellType::willowShell);
		return type;
	}

	void launchConfig(const ShellConfiguration& config, const float x, const float height)
	{
		Shell* const shell = new Shell(config);
		shell->launch(x, height);
	}

	void scheduleLaunch(const float delay,
	                    const ShellConfiguration& config,
	                    const float x,
	                    const float height)
	{
		pendingLaunches.push_back(PendingLaunch{ delay, config, x, height });
	}

	void processPendingLaunches(const float timeStep)
	{
		for (std::vector<PendingLaunch>::iterator it = pendingLaunches.begin(); it != pendingLaunches.end();)
		{
			it->remaining -= timeStep;
			if (it->remaining <= 0.f)
			{
				launchConfig(it->config, it->x, it->y);
				it = pendingLaunches.erase(it);
			}
			else
			{
				++it;
			}
		}
	}

	float seqRandomShell()
	{
		const LaunchSize launchSize = getRandomShellSize();
		Shell* const shell = new Shell(getShellConfig(ShellType::random, launchSize.size));
		shell->launch(launchSize.x, launchSize.height);

		float extraDelay = shell->starLife;
		if (shell->fallingLeaves)
		{
			extraDelay = 4.6f;
		}
		return 0.9f + Random::genFloat() * 0.6f + extraDelay;
	}

	float seqRandomFastShell()
	{
		const ShellType type = randomFastShellType();
		const LaunchSize launchSize = getRandomShellSize();
		Shell* const shell = new Shell(getShellConfig(type, launchSize.size));
		shell->launch(launchSize.x, launchSize.height);
		return 0.9f + Random::genFloat() * 0.6f + shell->starLife;
	}

	float seqTwoRandom()
	{
		const LaunchSize size1 = getRandomShellSize();
		const LaunchSize size2 = getRandomShellSize();
		const ShellConfiguration config1 = getShellConfig(randomShellType(), size1.size);
		const ShellConfiguration config2 = getShellConfig(randomShellType(), size2.size);

		const float leftOffset = Random::genFloat() * 0.2f - 0.1f;
		const float rightOffset = Random::genFloat() * 0.2f - 0.1f;

		launchConfig(config1, 0.3f + leftOffset, size1.height);
		scheduleLaunch(0.1f, config2, 0.7f + rightOffset, size2.height);

		float extraDelay = fmaxf(config1.starLife, config2.starLife);
		if (config1.fallingLeaves || config2.fallingLeaves)
		{
			extraDelay = 4.6f;
		}
		return 0.9f + Random::genFloat() * 0.6f + extraDelay;
	}

	float seqTriple()
	{
		const ShellType type = randomFastShellType();
		const float baseSize = ShellConfiguration::globalShellSize;
		const float smallSize = fmaxf(0.f, baseSize - 1.25f);

		const float offset = Random::genFloat() * 0.08f - 0.04f;
		launchConfig(getShellConfig(type, baseSize), 0.5f + offset, 0.7f);

		const float leftDelay = 1.f + Random::genFloat() * 0.4f;
		const float rightDelay = 1.f + Random::genFloat() * 0.4f;

		scheduleLaunch(leftDelay,
		               getShellConfig(type, smallSize),
		               0.2f + Random::genFloat() * 0.08f - 0.04f,
		               0.1f);
		scheduleLaunch(rightDelay,
		               getShellConfig(type, smallSize),
		               0.8f + Random::genFloat() * 0.08f - 0.04f,
		               0.1f);

		return 4.f;
	}

	float seqPyramid()
	{
		const int barrageCountHalf = 7;
		const float largeSize = ShellConfiguration::globalShellSize;
		const float smallSize = fmaxf(0.f, largeSize - 3.f);
		const ShellType mainType =
			Random::genFloat() < 0.78f ? ShellType::crysanthemumShell : ShellType::ringShell;

		float delay = 0.f;
		for (int count = 0; count <= barrageCountHalf; ++count)
		{
			if (count == barrageCountHalf)
			{
				scheduleLaunch(delay, getShellConfig(ShellType::random, largeSize), 0.5f, 0.75f);
			}
			else
			{
				const float offset = static_cast<float>(count) / static_cast<float>(barrageCountHalf) * 0.5f;
				const float delayOffset = Random::genFloat() * 0.03f + 0.03f;
				const float height = offset <= 0.5f ? offset / 0.5f : (1.f - offset) / 0.5f;

				scheduleLaunch(delay, getShellConfig(mainType, smallSize), offset, height * 0.42f);
				scheduleLaunch(delay + delayOffset,
				               getShellConfig(mainType, smallSize),
				               1.f - offset,
				               height * 0.42f);
			}
			delay += 0.2f;
		}

		return 3.4f + static_cast<float>(barrageCountHalf) * 0.25f;
	}

	float seqSmallBarrage()
	{
		lastSmallBarrageTime = elapsedTime;

		const int barrageCount = 11;
		const int specialIndex = 3;
		const float shellSize = fmaxf(0.f, ShellConfiguration::globalShellSize - 2.f);
		const ShellType mainType =
			Random::genFloat() < 0.78f ? ShellType::crysanthemumShell : ShellType::ringShell;
		const ShellType specialType = randomFastShellType();

		const auto launchShell = [this, shellSize, mainType, specialType](const float x, const bool useSpecial)
		{
			const float height = (cosf(x * 5.f * Math::pi + Math::halfPi) + 1.f) / 2.f;
			launchConfig(getShellConfig(useSpecial ? specialType : mainType, shellSize), x, height * 0.75f);
		};

		int count = 0;
		float delay = 0.f;
		while (count < barrageCount)
		{
			if (count == 0)
			{
				launchShell(0.5f, false);
				count += 1;
			}
			else
			{
				const float offset =
					static_cast<float>(count + 1) / static_cast<float>(barrageCount) / 2.f;
				const float delayOffset = Random::genFloat() * 0.03f + 0.03f;
				const bool useSpecial = count == specialIndex;

				scheduleLaunch(delay,
				               getShellConfig(useSpecial ? specialType : mainType, shellSize),
				               0.5f + offset,
				               (cosf((0.5f + offset) * 5.f * Math::pi + Math::halfPi) + 1.f) / 2.f * 0.75f);
				scheduleLaunch(delay + delayOffset,
				               getShellConfig(useSpecial ? specialType : mainType, shellSize),
				               0.5f - offset,
				               (cosf((0.5f - offset) * 5.f * Math::pi + Math::halfPi) + 1.f) / 2.f * 0.75f);
				count += 2;
			}
			delay += 0.2f;
		}

		return 3.4f + static_cast<float>(barrageCount) * 0.12f;
	}

	float startSequence()
	{
		if (isFirstSeq)
		{
			isFirstSeq = false;
			launchConfig(getShellConfig(ShellType::crysanthemumShell, ShellConfiguration::globalShellSize),
			             0.5f,
			             0.5f);
			return 2.4f;
		}

		if (finale)
		{
			seqRandomFastShell();
			if (currentFinaleCount < finaleCount)
			{
				currentFinaleCount++;
				return finaleInterval;
			}
			currentFinaleCount = 0;
			return 6.f;
		}

		if (autoSequenceMode == 0)
		{
			const float rand = Random::genFloat();

			if (rand < 0.08f && elapsedTime - lastSmallBarrageTime > 15.f)
			{
				return seqSmallBarrage();
			}

			if (rand < 0.1f)
			{
				return seqPyramid();
			}

			if (rand < 0.6f)
			{
				return seqRandomShell();
			}

			if (rand < 0.8f)
			{
				return seqTwoRandom();
			}

			return seqTriple();
		}

		switch (autoSequenceMode)
		{
		case 1:
			return seqRandomShell();
		case 2:
			return seqRandomFastShell();
		case 3:
			return seqTwoRandom();
		case 4:
			return seqTriple();
		case 5:
			return seqPyramid();
		case 6:
			return seqSmallBarrage();
		default:
			return seqRandomShell();
		}
	}

	void updateAutoLaunch(const float timeStep)
	{
		processPendingLaunches(timeStep);

		if (!autoLaunch)
		{
			return;
		}

		autoLaunchTime -= timeStep;
		if (autoLaunchTime <= 0.f)
		{
			autoLaunchTime = startSequence() * 1.25f * autoLaunchDelayScale;
		}
	}

	void updateParticles(const float timeStep)
	{
		const float starDrag = 1.f - (1.f - Star::airDrag) * speed;

		const float starDragHeavy = 1.f - (1.f - Star::airDragHeavy) * speed;

		const float sparkDrag = 1.f - (1.f - Spark::airDrag) * speed;

		const float gAcc = timeStep * GRAVITY;

		for (std::list<Star*>::iterator it = Star::active->begin(); it != Star::active->end();)
		{
			Star* const star = *it;

			star->life -= timeStep;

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
					star->sparkTimer -= timeStep;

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

			spark->life -= timeStep;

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
			if (star->color == Fireworks::Invisible)
			{
				continue;
			}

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

	void fadeAccumulation(const float fadeAlpha)
	{
		context->setPipelineState(*trailFadeState);

		context->setViewportSimple(accumulationTexture->get2Dimension());

		context->setPrimitiveTopology(TOPOLOGY::TRIANGLELIST);

		context->setRenderTargets({ accumulationTexture->getRTVMip(0) }, {});

		SETCONSTS({ context->setPSConstants(1, &fadeAlpha, co); });

		context->drawQuad();
	}

	void drawBurstFlashes()
	{
		if (burstFlashes.empty())
		{
			return;
		}

		context->setPipelineState(*burstFlashState);

		context->setViewportSimple(accumulationTexture->get2Dimension());

		context->setPrimitiveTopology(TOPOLOGY::TRIANGLELIST);

		context->setRenderTargets({ accumulationTexture->getRTVMip(0) }, {});

		const float width = static_cast<float>(Graphics::getWidth());

		const float height = static_cast<float>(Graphics::getHeight());

		while (!burstFlashes.empty())
		{
			const BurstFlash flash = burstFlashes.back();

			burstFlashes.pop_back();

			float params[4] = { flash.x / width, 1.f - flash.y / height, flash.radius, 0.f };

			SETCONSTS({ context->setPSConstants(4, params, co); });

			context->drawQuad();
		}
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

	RenderTextureViewPtr accumulationTexture;

	RenderTextureViewPtr resolveTexture;

	uint32_t msaaSampleLevel = 0u;

	GraphicsStatePtr additiveBlitState;

	ShaderPtr trailFadePS;

	GraphicsStatePtr trailFadeState;

	ShaderPtr burstFlashPS;

	GraphicsStatePtr burstFlashState;

	Color currentSkyColor;

	Color targetSkyColor;

	float speed;

	bool accumulationInitialized;

	bool autoLaunch = true;

	bool finale = false;

	int autoSequenceMode = 0;

	float autoLaunchDelayScale = 1.f;

	float autoLaunchTime = 0.f;

	bool isFirstSeq = true;

	int currentFinaleCount = 0;

	int finaleCount = 32;

	float finaleInterval = 0.17f;

	float elapsedTime = 0.f;

	float lastSmallBarrageTime = 0.f;

	std::vector<PendingLaunch> pendingLaunches;

	std::list<Star*> starActive;

	std::list<Star*> starPool;

	std::list<Spark*> sparkActive;

	std::list<Spark*> sparkPool;
};

#include"Objects.h"

#include <Gear/Core/Graphics.h>

Star* Star::global;

Shell* Shell::global;

Shell* Shell::inner;

std::list<Star*>* Star::active = nullptr;

std::list<Star*>* Star::pool = nullptr;

std::list<Spark*>* Spark::active = nullptr;

std::list<Spark*>* Spark::pool = nullptr;

float global_sparkFreq;
float global_sparkSpeed;
float global_sparkLife;
float global_sparkLifeVariation;

float global_ringStartAngle;
float global_ringSquash;

float global_x;
float global_y;

std::vector<BurstFlash> burstFlashes;

void addBurstFlash(const float x, const float y, const float radius)
{
	burstFlashes.push_back(BurstFlash{ x, y, radius });
}

template<typename ParticleFactory>
void createParticleArc(const float& start, const float& arcLength, const float& count, const float& randomness, ParticleFactory particleFactory)
{
	const float angleDelta = arcLength / count;

	const float end = start + arcLength - (angleDelta * 0.5f);

	if (end > start)
	{
		for (float angle = start; angle < end; angle += angleDelta)
		{
			particleFactory(angle + Random::genFloat() * angleDelta * randomness);
		}
	}
	else
	{
		for (float angle = start; angle > end; angle += angleDelta)
		{
			particleFactory(angle + Random::genFloat() * angleDelta * randomness);
		}
	}
}

template<typename ParticleFactory>
void createBurst(const float& count, ParticleFactory particleFactory, const float& startAngle = 0, const float arcLength = Math::twoPi)
{
	const float R = 0.5f * sqrtf(count / Math::pi);

	const float C = 2.f * R * Math::pi;

	const float C_HALF = C / 2.f;

	for (float i = 0.f; i <= C_HALF; i++)
	{
		const float ringAngle = i / C_HALF * Math::halfPi;
		const float ringSize = cosf(ringAngle);
		const float partsPerFullRing = C * ringSize;
		const float partsPerArc = partsPerFullRing * (arcLength / Math::twoPi);

		const float angleInc = Math::twoPi / partsPerFullRing;
		const float angleOffset = Random::genFloat() * angleInc + startAngle;
		const float maxRandomAngleOffset = angleInc * 0.33f;

		for (float j = 0.f; j < partsPerArc; j++)
		{
			const float randomAngleOffset = Random::genFloat() * maxRandomAngleOffset;
			const float angle = angleInc * j + angleOffset + randomAngleOffset;
			particleFactory(angle, ringSize);
		}
	}
}

void crossetteEffect()
{
	const float startAngle = Random::genFloat() * Math::halfPi;
	auto particleFactory = [](const float& angle)
	{
		Star::add(
			Star::global->x,
			Star::global->y,
			Star::global->color,
			angle,
			Random::genFloat() * 0.6f + 0.75f,
			0.6f
		);
	};
	createParticleArc(startAngle, Math::twoPi, 4, 0.5f, particleFactory);
}

void floralEffect()
{
	const int count = 30;
	auto particleFactory = [](const float& angle, const float& speedMult)
	{
		Star* const star = Star::add(
			Star::global->x,
			Star::global->y,
			Star::global->color,
			angle,
			speedMult * 2.4f,
			Random::genFloat() * .3f + 1.f,
			Star::global->speedX,
			Star::global->speedY
		);
	};
	createBurst(count, particleFactory);

	addBurstFlash(Star::global->x, Star::global->y, 46.f);
}

void fallingLeavesEffect()
{
	auto particleFactory = [](const float& angle, const float& speedMult)
	{
		Star* const star = Star::add(
			Star::global->x,
			Star::global->y,
			Fireworks::Invisible,
			angle,
			speedMult * 2.4f,
			2.4f + Random::genFloat() * 0.6f,
			Star::global->speedX,
			Star::global->speedY
		);
		star->sparkColor = Fireworks::Gold;
		star->sparkFreq = 0.048f;
		star->sparkSpeed = 0.28f;
		star->sparkLife = 0.75f;
		star->sparkLifeVariation = 3.2f;
	};
	createBurst(7, particleFactory);

	addBurstFlash(Star::global->x, Star::global->y, 46.f);
}

void crackleEffect()
{
	const int count = 32;
	auto particleFactory = [](const float& angle)
	{
		Spark::add(
			Star::global->x,
			Star::global->y,
			Fireworks::Gold,
			angle,
			powf(Random::genFloat(), 0.45f) * 2.4f,
			0.3f + Random::genFloat() * 0.2f
		);
	};
	createParticleArc(0, Math::twoPi, count, 1.8f, particleFactory);
}

Star* Star::add(const float& x, const float& y, const Color& color, const float& angle, const float& speed, const float& life, const float& speedOffX, const float& speedOffY)
{
	Star* instance = nullptr;

	if (!pool->empty())
	{
		instance = pool->back();
		pool->pop_back();
	}
	else
	{
		instance = new Star();
	}

	instance->visible = true;
	instance->heavy = false;
	instance->x = x;
	instance->y = y;
	instance->preX = x;
	instance->preY = y;
	instance->color = color;
	instance->speedX = sinf(angle) * speed + speedOffX;
	instance->speedY = cosf(angle) * speed + speedOffY;
	instance->life = life;
	instance->fullLife = life;
	instance->spinAngle = Random::genFloat() * Math::twoPi;
	instance->spinSpeed = 0.8f;
	instance->spinRadius = 0;
	instance->sparkFreq = 0;
	instance->sparkSpeed = 1;
	instance->sparkTimer = 0;
	instance->sparkColor = color;
	instance->sparkLife = 0.75f;
	instance->sparkLifeVariation = 0.25f;
	instance->strobe = false;
	instance->haveSecondColor = false;
	instance->transitionTime = 0;
	instance->colorChanged = false;
	instance->strobeFreq = 0;

	instance->onDeath = nullptr;
	instance->shell = nullptr;

	active->push_back(instance);
	return instance;
}

void Star::returnInstance(Star* const star)
{
	global = star;
	if (star->onDeath)
	{
		star->onDeath();
	}
	else if (star->shell)
	{
		Shell::global = star->shell;
		star->shell->burst();
		delete star->shell;
		star->shell = nullptr;
	}
	pool->push_back(star);
}

Spark* Spark::add(const float& x, const float& y, const Color& color, const float& angle, const float& speed, const float& life)
{
	Spark* instance;

	if (!pool->empty())
	{
		instance = pool->back();
		pool->pop_back();
	}
	else
	{
		instance = new Spark();
	}

	instance->x = x;
	instance->y = y;
	instance->preX = x;
	instance->preY = y;
	instance->color = color;
	instance->speedX = sinf(angle) * speed;
	instance->speedY = cosf(angle) * speed;
	instance->life = life;

	active->push_back(instance);
	return instance;
}

void Spark::returnInstance(Spark* const spark)
{
	pool->push_back(spark);
}

Shell::Shell(const ShellConfiguration& config) :
	comet(nullptr)
{
	spreadSize = config.spreadSize;

	starCount = config.starCount;

	starLife = config.starLife;

	starLifeVariation = config.starLifeVariation;

	glitter = config.glitter;

	color = config.hasColor ? config.color : randomColor();

	color2 = config.color2;

	secondColor = config.secondColor;

	glitterColor = config.glitterColor;

	//原版为 options.glitterColor || this.color，Color 默认初始化为全 0，alpha 为 0 时视为未指定
	if (glitterColor.a == 0.f)
	{
		glitterColor = color;
	}

	pistilColor = config.pistilColor;

	strobeColor = config.strobeColor;

	streamers = config.streamers;

	crossette = config.crossette;

	floral = config.floral;

	crackle = config.crackle;

	horseTail = config.horseTail;

	pistil = config.pistil;

	ring = config.ring;

	haveSecondColor = config.haveSecondColor;

	fallingLeaves = config.fallingLeaves;

	strobe = config.strobe;

	haveStrobeColor = config.haveStrobeColor;

	twoColors = config.twoColors;

	randomStarColor = config.randomStarColor;

	starLifeVariation = config.starLifeVariation != 0.f ? config.starLifeVariation : 0.125f;

	if (!starCount)
	{
		const float density = config.starDensity != 0.f ? config.starDensity : 1.f;
		const float scaledSize = spreadSize / 54.f;
		starCount = fmaxf(6.f, scaledSize * scaledSize * density);
	}
}

void Shell::launch(const float& position, const float& launchHeight)
{
	const float width = static_cast<float>(Gear::Core::Graphics::getWidth());
	const float height = static_cast<float>(Gear::Core::Graphics::getHeight());

	const float hpad = 60.f;
	const float vpad = 50.f;
	const float minHeightPercent = 0.45f;
	const float minHeight = height - height * minHeightPercent;

	const float launchX = position * (width - hpad * 2.f) + hpad;
	const float launchY = 0.f;
	const float burstY = minHeight - (launchHeight * (minHeight - vpad));
	const float launchDistance = height - burstY;
	const float launchVelocity = powf(launchDistance * 0.04f, 0.64f);

	const Color targetColor = (twoColors || randomStarColor) ? Fireworks::White : color;

	Star* const comet = Star::add(
		launchX,
		launchY,
		targetColor,
		0.f,
		launchVelocity * (horseTail ? 1.2f : 1.0f),
		launchVelocity * (horseTail ? 0.1f : 0.4f)
	);

	this->comet = comet;
	this->comet->shell = this;

	comet->heavy = true;
	comet->spinRadius = Random::genFloat() * (0.85f - 0.32f) + 0.32f;
	comet->sparkFreq = 0.008f;
	comet->sparkLife = 0.32f;
	comet->sparkLifeVariation = 3.f;

	if (glitter == Glitter::willow || fallingLeaves)
	{
		//固定高画质：原版 20 / quality(3) ms
		comet->sparkFreq = 20.f / 3.f / 1000.f;
		comet->sparkSpeed = 0.5f;
		comet->sparkLife = 0.5f;
	}

	if (color == Fireworks::Invisible)
	{
		comet->sparkColor = Fireworks::Gold;
	}

	if (Random::genFloat() > 0.4f && !horseTail)
	{
		comet->haveSecondColor = true;
		comet->secondColor = Fireworks::Invisible;
		comet->transitionTime = powf(Random::genFloat(), 1.5f) * 0.7f + 0.5f;
	}

}

void Shell::burst()
{
	switch (Shell::global->glitter)
	{
	case Glitter::light:
		global_sparkFreq = 0.4f;
		global_sparkSpeed = 0.3f;
		global_sparkLife = 0.3f;
		global_sparkLifeVariation = 2.f;
		break;
	case Glitter::medium:
		global_sparkFreq = 0.2f;
		global_sparkSpeed = 0.44f;
		global_sparkLife = 0.7f;
		global_sparkLifeVariation = 2.f;
		break;
	case Glitter::heavy:
		global_sparkFreq = 0.08f;
		global_sparkSpeed = 0.8f;
		global_sparkLife = 1.4f;
		global_sparkLifeVariation = 2.f;
		break;
	case Glitter::thick:
		global_sparkFreq = 0.016f;
		global_sparkSpeed = 1.65f;
		global_sparkLife = 1.4f;
		global_sparkLifeVariation = 3.f;
		break;
	case Glitter::streamer:
		global_sparkFreq = 0.032f;
		global_sparkSpeed = 1.05f;
		global_sparkLife = 0.62f;
		global_sparkLifeVariation = 2.f;
		break;
	case Glitter::willow:
		global_sparkFreq = 0.12f;
		global_sparkSpeed = 0.34f;
		global_sparkLife = 1.4f;
		global_sparkLifeVariation = 3.8f;
		break;
	default:
		break;
	}

	global_sparkFreq /= 3.f;

	Color burstColor = Shell::global->color;

	const bool perStarRandomColor = Shell::global->randomStarColor;

	auto particleFactory = [&burstColor, perStarRandomColor](const float& anlge, const float& speedMult)
	{
		const float speed = Shell::global->spreadSize / 96;

		const float standardInitialSpeed = Shell::global->spreadSize / 1800.f;

		float local_speedOffX;

		float local_speedOffY;

		if (Shell::global->horseTail && Shell::global->comet)
		{
			local_speedOffX = Shell::global->comet->speedX;
			local_speedOffY = Shell::global->comet->speedY;
		}
		else
		{
			local_speedOffX = 0;
			local_speedOffY = standardInitialSpeed;
		}

		const Color starColor = perStarRandomColor ? randomColor() : burstColor;

		Star* star = Star::add(
			Star::global->x,
			Star::global->y,
			starColor,
			anlge,
			speedMult * speed,
			Shell::global->starLife + Random::genFloat() * Shell::global->starLife * Shell::global->starLifeVariation,
			local_speedOffX,
			local_speedOffY
		);

		if (Shell::global->haveSecondColor)
		{
			star->haveSecondColor = true;
			star->transitionTime = Shell::global->starLife * (Random::genFloat() * 0.05f + 0.32f);
			star->secondColor = Shell::global->secondColor;
		}

		if (Shell::global->strobe)
		{
			star->transitionTime = Shell::global->starLife * (Random::genFloat() * 0.08f + 0.46f);
			star->strobe = true;
			star->strobeFreq = Random::genFloat() * 0.02f + 0.04f;
			if (Shell::global->haveStrobeColor)
			{
				star->haveSecondColor = true;
				star->secondColor = Shell::global->strobeColor;
			}
		}

		if (Shell::global->crossette)
		{
			star->onDeath = crossetteEffect;
		}
		else if (Shell::global->crackle)
		{
			star->onDeath = crackleEffect;
		}
		else if (Shell::global->floral)
		{
			star->onDeath = floralEffect;
		}
		else if (Shell::global->fallingLeaves)
		{
			star->onDeath = fallingLeavesEffect;
		}

		if (Shell::global->glitter != Glitter::none)
		{
			star->sparkFreq = global_sparkFreq;
			star->sparkSpeed = global_sparkSpeed;
			star->sparkLife = global_sparkLife;
			star->sparkLifeVariation = global_sparkLifeVariation;
			star->sparkColor = Shell::global->glitterColor;
			star->sparkTimer = Random::genFloat() * star->sparkFreq;
		}

	};

	if (Shell::global->ring)
	{
		global_ringStartAngle = Random::genFloat() * Math::pi;
		global_ringSquash = powf(Random::genFloat(), 2) * 0.85f + 0.15f;

		auto particleFactory = [](const float& angle)
		{
			const float speed = Shell::global->spreadSize / 96;
			const float initSpeedX = sinf(angle) * speed * global_ringSquash;
			const float initSpeedY = cosf(angle) * speed;
			const float newSpeed = sqrtf(initSpeedX * initSpeedX + initSpeedY * initSpeedY);
			const float newAngle = atan2f(initSpeedY, initSpeedX) + Math::halfPi + global_ringStartAngle;
			Star* const star = Star::add(
				Star::global->x,
				Star::global->y,
				Shell::global->color,
				newAngle,
				newSpeed,
				Shell::global->starLife + Random::genFloat() * Shell::global->starLife * Shell::global->starLifeVariation
			);

			if (Shell::global->glitter != Glitter::none)
			{
				star->sparkFreq = global_sparkFreq;
				star->sparkSpeed = global_sparkSpeed;
				star->sparkLife = global_sparkLife;
				star->sparkLifeVariation = global_sparkLifeVariation;
				star->sparkColor = Shell::global->glitterColor;
				star->sparkTimer = Random::genFloat() * star->sparkFreq;
			}
		};
		createParticleArc(0, Math::twoPi, starCount, 0, particleFactory);
	}
	else if (Shell::global->twoColors)
	{
		if (Random::genFloat() < 0.5f)
		{
			const float start = Random::genFloat() * Math::pi;
			const float start2 = start + Math::pi;
			const float arc = Math::pi;

			burstColor = Shell::global->color;
			createBurst(starCount, particleFactory, start, arc);

			burstColor = Shell::global->color2;
			createBurst(starCount, particleFactory, start2, arc);
		}
		else
		{
			burstColor = Shell::global->color;
			createBurst(starCount / 2, particleFactory);

			burstColor = Shell::global->color2;
			createBurst(starCount / 2, particleFactory);
		}
	}
	else
	{
		createBurst(starCount, particleFactory);
	}

	if (pistil)
	{
		ShellConfiguration innerConfig;
		innerConfig.spreadSize = spreadSize * 0.5f;
		innerConfig.starLife = starLife * 0.6f;
		innerConfig.starLifeVariation = starLifeVariation;
		innerConfig.starDensity = 1.4f;
		innerConfig.setColor(pistilColor);
		innerConfig.glitter = Glitter::light;
		innerConfig.glitterColor = pistilColor == Fireworks::Gold ? Fireworks::Gold : Fireworks::White;
		Shell* innerShell = new Shell(innerConfig);
		Shell::inner = innerShell;
		global_x = comet->x;
		global_y = comet->y;
		innerShell->burstInner();
		delete innerShell;
		Shell::inner = nullptr;
	}
	if (streamers)
	{
		ShellConfiguration innerConfig;
		innerConfig.spreadSize = spreadSize * 0.9f;
		innerConfig.starLife = starLife * 0.8f;
		innerConfig.starLifeVariation = starLifeVariation;
		innerConfig.starCount = floorf(fmaxf(6, spreadSize / 45.f));
		innerConfig.setColor(Fireworks::White);
		innerConfig.glitter = Glitter::streamer;
		Shell* innerShell = new Shell(innerConfig);
		Shell::inner = innerShell;
		global_x = comet->x;
		global_y = comet->y;
		innerShell->burstInner();
		delete innerShell;
		Shell::inner = nullptr;
	}

	addBurstFlash(Star::global->x, Star::global->y, spreadSize / 4.f);
}

void Shell::burstInner()
{
	switch (Shell::inner->glitter)
	{
	case Glitter::light:
		global_sparkFreq = 0.4f;
		global_sparkSpeed = 0.3f;
		global_sparkLife = 0.3f;
		global_sparkLifeVariation = 2.f;
		break;
	case Glitter::streamer:
		global_sparkFreq = 0.032f;
		global_sparkSpeed = 1.05f;
		global_sparkLife = 0.62f;
		global_sparkLifeVariation = 2.f;
		break;
	default:
		break;
	}

	global_sparkFreq /= 3.f;

	auto particleFactory = [](const float& anlge, const float& speedMult)
	{
		const float speed = Shell::inner->spreadSize / 96;

		const float standardInitialSpeed = Shell::inner->spreadSize / 1800.f;

		Star* star = Star::add(
			global_x,
			global_y,
			Shell::inner->color,
			anlge,
			speedMult * speed,
			Shell::inner->starLife + Random::genFloat() * Shell::inner->starLife * Shell::inner->starLifeVariation,
			0,
			standardInitialSpeed
		);

		star->sparkFreq = global_sparkFreq;
		star->sparkSpeed = global_sparkSpeed;
		star->sparkLife = global_sparkLife;
		star->sparkLifeVariation = global_sparkLifeVariation;
		star->sparkColor = Shell::inner->glitterColor;
		star->sparkTimer = Random::genFloat() * star->sparkFreq;

	};

	createBurst(starCount, particleFactory);

	addBurstFlash(global_x, global_y, spreadSize / 4.f);
}
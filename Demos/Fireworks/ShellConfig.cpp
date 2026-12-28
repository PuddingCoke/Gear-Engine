#include "ShellConfig.h"

float ShellConfiguration::globalShellSize = 3.f;

namespace
{
	Color lastRandomColor{ 0.f, 0.f, 0.f, 0.f };

	bool hasLastRandomColor = false;
}

Color randomColorSimple()
{
	const uint32_t index = static_cast<uint32_t>(Random::genFloat() * 6.f);

	switch (index)
	{
	case 0:
		return Fireworks::Red;
	case 1:
		return Fireworks::Green;
	case 2:
		return Fireworks::Blue;
	case 3:
		return Fireworks::Purple;
	case 4:
		return Fireworks::Gold;
	default:
		return Fireworks::White;
	}
}

Color randomColor(const bool limitWhite, const bool notSame, const Color* const notColor)
{
	Color color = randomColorSimple();

	if (limitWhite && color == Fireworks::White && Random::genFloat() < 0.6f)
	{
		color = randomColorSimple();
	}

	if (notSame)
	{
		while (hasLastRandomColor && color == lastRandomColor)
		{
			color = randomColorSimple();
		}
	}
	else if (notColor)
	{
		while (color == *notColor)
		{
			color = randomColorSimple();
		}
	}

	lastRandomColor = color;

	hasLastRandomColor = true;

	return color;
}

Color whiteOrGold()
{
	return Random::genFloat() < 0.5f ? Fireworks::Gold : Fireworks::White;
}

Color makeDifColor(const Color& color)
{
	return randomColor(false, false, &color);
}

Color makePistilColor(const Color& shellColor)
{
	if (shellColor == Fireworks::White || shellColor == Fireworks::Gold)
	{
		return makeDifColor(shellColor);
	}
	else
	{
		return whiteOrGold();
	}
}

ShellConfiguration crysanthemumShell(const float size)
{
	ShellConfiguration config;

	const bool glitter = Random::genFloat() < 0.25f;

	const bool singleColor = Random::genFloat() < 0.72f;

	const bool pistil = singleColor && Random::genFloat() < 0.42f;

	if (!singleColor)
	{
		config.setColor(randomColor());
		config.color2 = randomColor(false, true);
	}
	else
	{
		config.setColor(randomColor(true));
	}

	config.shellSize = size;

	config.spreadSize = 300.f + size * 100.f;

	config.starLife = 0.9f + config.shellSize * 0.2f;

	//固定高画质：原版 isHighQuality 时 starDensity 固定为 1.2
	config.starDensity = 1.2f;

	config.glitter = glitter ? Glitter::light : Glitter::none;

	config.glitterColor = whiteOrGold();

	config.pistil = pistil;

	if (pistil)
	{
		config.pistilColor = makePistilColor(config.color);
	}

	if (!singleColor)
	{
		config.twoColors = true;
	}
	else if (Random::genFloat() < 0.2f || config.color == Fireworks::White)
	{
		config.haveSecondColor = true;
		if (pistil)
		{
			config.secondColor = config.pistilColor;
		}
		else
		{
			config.secondColor = randomColor(true, false, &config.color);
		}
	}

	config.streamers =
		!pistil && (!singleColor || config.color != Fireworks::White) && Random::genFloat() < 0.42f;

	return config;
}

ShellConfiguration ghostShell(const float size)
{
	ShellConfiguration config = crysanthemumShell(size);

	config.starLife *= 1.5f;

	const Color ghostColor = randomColor(false, false, &Fireworks::White);

	config.streamers = true;

	//原版这里虽然计算了局部 pistil/pistilColor，但没有写回 shell，实际继承 crysanthemumShell 的值
	config.setColor(Fireworks::Invisible);

	config.twoColors = false;

	config.randomStarColor = false;

	config.haveSecondColor = true;

	config.secondColor = ghostColor;

	config.glitter = Glitter::none;

	return config;
}

ShellConfiguration strobeShell(const float size)
{
	ShellConfiguration config;

	config.shellSize = size;

	config.spreadSize = 280.f + size * 92.f;

	config.starLife = 1.1f + size * 0.2f;

	config.starLifeVariation = 0.4f;

	config.starDensity = 1.1f;

	config.setColor(randomColor(true));

	config.glitter = Glitter::light;

	config.glitterColor = Fireworks::White;

	config.strobe = true;

	if (Random::genFloat() < 0.5f)
	{
		config.haveStrobeColor = true;
		config.strobeColor = Fireworks::White;
	}
	else
	{
		config.haveStrobeColor = false;
	}

	config.pistil = Random::genFloat() < 0.5f;

	if (config.pistil)
	{
		config.pistilColor = makePistilColor(config.color);
	}

	return config;
}

ShellConfiguration palmShell(const float size)
{
	const bool thick = Random::genFloat() < 0.5f;

	ShellConfiguration config;

	config.shellSize = size;

	config.setColor(randomColor());

	config.spreadSize = 250.f + size * 75.f;

	config.starDensity = thick ? 0.15f : 0.4f;

	config.starLife = 1.8f + size * 0.2f;

	config.glitter = thick ? Glitter::thick : Glitter::heavy;

	return config;
}

ShellConfiguration ringShell(const float size)
{
	const bool pistil = Random::genFloat() < 0.75f;

	ShellConfiguration config;

	config.shellSize = size;

	config.ring = true;

	config.setColor(randomColor());

	config.spreadSize = 300.f + size * 100.f;

	config.starLife = 0.9f + size * 0.2f;

	config.starCount = 2.2f * Math::twoPi * (size + 1.f);

	config.pistil = pistil;

	if (pistil)
	{
		config.pistilColor = makePistilColor(config.color);
	}

	config.glitter = !pistil ? Glitter::light : Glitter::none;

	config.glitterColor = config.color == Fireworks::Gold ? Fireworks::Gold : Fireworks::White;

	config.streamers = Random::genFloat() < 0.3f;

	return config;
}

ShellConfiguration crossetteShell(const float size)
{
	ShellConfiguration config;

	config.shellSize = size;

	config.spreadSize = 300.f + size * 100.f;

	config.starLife = 0.75f + size * 0.16f;

	config.starLifeVariation = 0.4f;

	config.starDensity = 0.85f;

	config.setColor(randomColor(true));

	config.crossette = true;

	config.pistil = Random::genFloat() < 0.5f;

	if (config.pistil)
	{
		config.pistilColor = makePistilColor(config.color);
	}

	return config;
}

ShellConfiguration floralShell(const float size)
{
	ShellConfiguration config;

	config.shellSize = size;

	config.spreadSize = 300.f + size * 120.f;

	config.starDensity = 0.12f;

	config.starLife = 0.5f + size * 0.05f;

	config.starLifeVariation = 0.5f;

	if (Random::genFloat() < 0.65f)
	{
		config.randomStarColor = true;

		config.setColor(Fireworks::White);
	}
	else if (Random::genFloat() < 0.15f)
	{
		config.setColor(randomColor());
	}
	else
	{
		config.twoColors = true;

		config.setColor(randomColor());

		config.color2 = randomColor(false, true);
	}

	config.floral = true;

	return config;
}


ShellConfiguration fallingLeavesShell(const float size)
{
	ShellConfiguration config;

	config.shellSize = size;

	config.setColor(Fireworks::Invisible);

	config.spreadSize = 300.f + size * 120.f;

	config.starDensity = 0.12f;

	config.starLife = 0.5f + size * 0.05f;

	config.starLifeVariation = 0.5f;

	config.glitter = Glitter::medium;

	config.glitterColor = Fireworks::Gold;

	config.fallingLeaves = true;

	return config;
}

ShellConfiguration willowShell(const float size)
{
	ShellConfiguration config;

	config.shellSize = size;

	config.spreadSize = 300.f + size * 100.f;

	config.starDensity = 0.6f;

	config.starLife = 3.f + size * 0.3f;

	config.glitter = Glitter::willow;

	config.glitterColor = Fireworks::Gold;

	config.setColor(Fireworks::Invisible);

	return config;
}

ShellConfiguration crackleShell(const float size)
{
	ShellConfiguration config;

	config.shellSize = size;

	config.spreadSize = 380.f + size * 75.f;

	config.starDensity = 1.f;

	config.starLife = 0.6f + size * 0.1f;

	config.starLifeVariation = 0.32f;

	config.glitter = Glitter::light;

	config.glitterColor = Fireworks::Gold;

	config.setColor(Random::genFloat() < 0.75f ? Fireworks::Gold : randomColor());

	config.crackle = true;

	config.pistil = Random::genFloat() < 0.65f;

	if (config.pistil)
	{
		config.pistilColor = makePistilColor(config.color);
	}

	return config;
}

ShellConfiguration horsetailShell(const float size)
{
	ShellConfiguration config;

	config.shellSize = size;

	config.horseTail = true;

	config.setColor(randomColor());

	config.spreadSize = 250.f + size * 38.f;

	config.starDensity = 0.9f;

	config.starLife = 2.5f + size * 0.3f;

	config.glitter = Glitter::medium;
	
	config.glitterColor = Random::genFloat() < 0.5f ? whiteOrGold() : config.color;

	if (config.color == Fireworks::White)
	{
		config.strobe = true;
	}

	return config;
}

ShellConfiguration getShellConfig(ShellType type, const float size)
{

	if (type == ShellType::random)
	{
		if (Random::genFloat() < 0.5f)
		{
			type = ShellType::crysanthemumShell;
		}
		else
		{
			type = static_cast<ShellType>(static_cast<int>(Random::genFloat() * 11.f) + 1);
		}
	}

	switch (type)
	{
	case ShellType::crysanthemumShell:
		return crysanthemumShell(size);
	case ShellType::ghostShell:
		return ghostShell(size);
	case ShellType::strobeShell:
		return strobeShell(size);
	case ShellType::palmShell:
		return palmShell(size);
	case ShellType::ringShell:
		return ringShell(size);
	case ShellType::crossetteShell:
		return crossetteShell(size);
	case ShellType::floralShell:
		return floralShell(size);
	case ShellType::fallingLeavesShell:
		return fallingLeavesShell(size);
	case ShellType::willowShell:
		return willowShell(size);
	case ShellType::crackleShell:
		return crackleShell(size);
	case ShellType::horsetailShell:
		return horsetailShell(size);
	default:
		return strobeShell(size);
	}
}

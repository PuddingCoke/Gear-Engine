#pragma once

#ifndef _SHELLCONFIG_H_
#define _SHELLCONFIG_H_

#include <Gear/Utils/Color.h>
#include <Gear/Utils/Math.h>
#include <Gear/Utils/Random.h>

using namespace Gear::Utils;

namespace Fireworks
{
	inline const Color Red{ 1.f, 0.f, 0x43 / 255.f, 1.f };

	inline const Color Green{ 0x14 / 255.f, 0xfc / 255.f, 0x56 / 255.f, 1.f };

	inline const Color Blue{ 0x1e / 255.f, 0x7f / 255.f, 1.f, 1.f };

	inline const Color Purple{ 0xe6 / 255.f, 0x0a / 255.f, 1.f, 1.f };

	inline const Color Gold{ 1.f, 0xbf / 255.f, 0x36 / 255.f, 1.f };

	inline const Color White{ 1.f, 1.f, 1.f, 1.f };

	inline const Color Invisible{ 0.f, 0.f, 0.f, 0.f };
}

Color randomColorSimple();

Color randomColor(const bool limitWhite = false, const bool notSame = false, const Color* const notColor = nullptr);

enum class Glitter
{
	none, light, medium, heavy, thick, streamer, willow
};

struct ShellConfiguration
{
	float shellSize = 0.f;

	float spreadSize = 0.f;

	float starCount = 0.f;

	float starLife = 0.f;

	float starLifeVariation = 0.f;

	float starDensity = 0.f;

	Glitter glitter = Glitter::none;

	Color color{ 0.f, 0.f, 0.f, 0.f };

	bool hasColor = false;

	Color color2{ 0.f, 0.f, 0.f, 0.f };

	Color secondColor{ 0.f, 0.f, 0.f, 0.f };

	Color glitterColor{ 0.f, 0.f, 0.f, 0.f };

	Color pistilColor{ 0.f, 0.f, 0.f, 0.f };

	Color strobeColor{ 0.f, 0.f, 0.f, 0.f };

	bool streamers = false;

	bool crossette = false;

	bool floral = false;

	bool crackle = false;

	bool horseTail = false;

	bool pistil = false;

	bool ring = false;

	bool haveSecondColor = false;

	bool fallingLeaves = false;

	bool strobe = false;

	bool haveStrobeColor = false;

	bool twoColors = false;

	bool randomStarColor = false;

	void setColor(const Color& colorValue)
	{
		color = colorValue;

		hasColor = true;
	}

	static float globalShellSize;
};

enum class ShellType
{
	random,
	crysanthemumShell,
	ghostShell,
	strobeShell,
	palmShell,
	ringShell,
	crossetteShell,
	floralShell,
	fallingLeavesShell,
	willowShell,
	crackleShell,
	horsetailShell
};

ShellConfiguration crysanthemumShell(const float size = ShellConfiguration::globalShellSize);

ShellConfiguration ghostShell(const float size = ShellConfiguration::globalShellSize);

ShellConfiguration strobeShell(const float size = ShellConfiguration::globalShellSize);

ShellConfiguration palmShell(const float size = ShellConfiguration::globalShellSize);

ShellConfiguration ringShell(const float size = ShellConfiguration::globalShellSize);

ShellConfiguration crossetteShell(const float size = ShellConfiguration::globalShellSize);

ShellConfiguration floralShell(const float size = ShellConfiguration::globalShellSize);

ShellConfiguration fallingLeavesShell(const float size = ShellConfiguration::globalShellSize);

ShellConfiguration willowShell(const float size = ShellConfiguration::globalShellSize);

ShellConfiguration crackleShell(const float size = ShellConfiguration::globalShellSize);

ShellConfiguration horsetailShell(const float size = ShellConfiguration::globalShellSize);

ShellConfiguration getShellConfig(ShellType type, const float size = ShellConfiguration::globalShellSize);

#endif // !_SHELLCONFIG_H_

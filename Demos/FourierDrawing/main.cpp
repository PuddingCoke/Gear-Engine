#include <Gear/Gear.h>

#include "MyGame.h"

int wmain(int argc, const wchar_t* argv[])
{
	InitializationParam param = InitializationParam::RealTime(1024, 1024, L"Fourier Drawing", true);

	try
	{
		Gear::EngineInitializeToken token(param, argc, argv);

		Gear::initGame(makeUnique<MyGame>());
	}
	catch (const std::exception& e)
	{
		Gear::failureExit(e);
	}
}

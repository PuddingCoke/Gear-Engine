#include <Gear/Core/GraphicsCommand/GpuEventCommand.h>

#include <cstdio>

namespace Gear::Core
{
	void GpuEventCommand::set(const Type typeParam, const char* const nameParam, const uint32_t colorParam)
	{
		type = typeParam;

		color = colorParam;

		if (nameParam)
		{
			std::snprintf(name, maxNameLength, "%s", nameParam);
		}
		else
		{
			name[0] = '\0';
		}
	}

	void GpuEventCommand::execute(GraphicsCommandExecuter& executer)
	{
		switch (type)
		{
		case Type::BEGIN:
			executer.beginEvent(name, color);
			break;

		case Type::END:
			executer.endEvent();
			break;

		case Type::MARKER:
			executer.setMarker(name, color);
			break;
		}
	}
}

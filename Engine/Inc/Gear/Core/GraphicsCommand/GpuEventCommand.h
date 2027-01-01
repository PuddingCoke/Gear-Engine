#ifndef _GEAR_CORE_GPUEVENTCOMMAND_H_
#define _GEAR_CORE_GPUEVENTCOMMAND_H_

#include "GraphicsCommand.h"

#include <cstddef>

#include <cstdint>

namespace Gear::Core
{
	class GpuEventCommand final : public GraphicsCommand, public CommandPool<GpuEventCommand>
	{
	public:

		enum class Type : uint8_t
		{
			BEGIN,
			END,
			MARKER
		};

		void set(const Type typeParam, const char* const nameParam, const uint32_t colorParam = 0u);

		void execute(GraphicsCommandExecuter& executer) override;

		//事件名长度上限（含结尾的'\0'），超出部分会被截断
		static constexpr size_t maxNameLength = 128u;

	private:

		Type type = Type::BEGIN;

		char name[maxNameLength] = {};

		uint32_t color = 0u;
	};
}

#endif // !_GEAR_CORE_GPUEVENTCOMMAND_H_

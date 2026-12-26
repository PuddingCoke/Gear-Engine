#ifndef _GEAR_CORE_SETVIEWPORTSCOMMAND_H_
#define _GEAR_CORE_SETVIEWPORTSCOMMAND_H_

#include "GraphicsCommand.h"

namespace Gear::Core
{
	class SetViewportsCommand : public GraphicsCommand, public CommandPool<SetViewportsCommand>
	{
	public:

		void set(const uint64_t viewportsPtrOffsetParam, const uint32_t numViewportsParam);

		void execute(GraphicsCommandExecuter& executer) override;

	private:

		/// @brief 视口缓存指针偏移量
		uint64_t viewportsPtrOffset;

		/// @brief 视口数量
		uint32_t numViewports;
	};
}

#endif

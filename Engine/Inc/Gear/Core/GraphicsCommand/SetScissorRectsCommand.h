#ifndef _GEAR_CORE_SETSCISSORRECTSCOMMAND_H_
#define _GEAR_CORE_SETSCISSORRECTSCOMMAND_H_

#include "GraphicsCommand.h"

namespace Gear::Core
{
	class SetScissorRectsCommand : public GraphicsCommand, public CommandPool<SetScissorRectsCommand>
	{
	public:

		void set(const uint64_t scissorRectsPtrOffsetParam, const uint32_t numScissorRectsParam);

		void execute(GraphicsCommandExecuter& executer) override;

	private:

		/// @brief 剪刀矩形缓存指针偏移量
		uint64_t scissorRectsPtrOffset;

		/// @brief 剪刀矩形数量
		uint32_t numScissorRects;
	};
}

#endif

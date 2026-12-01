#ifndef _GEAR_CORE_UPDATEBUFFERCOMMAND_H_
#define _GEAR_CORE_UPDATEBUFFERCOMMAND_H_

#include "GraphicsCommand.h"

namespace Gear::Core
{
	class UpdateBufferCommand : public GraphicsCommand, public CommandPool<UpdateBufferCommand>
	{
	public:

		void set(const Resource::BufferUpdateDesc& updateDescParam);

		void execute(GraphicsCommandExecuter& executer) override;

	private:

		Resource::BufferUpdateDesc updateDesc;
	};
}

#endif // !_GEAR_CORE_UPDATEBUFFERCOMMAND_H_

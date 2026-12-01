#ifndef _GEAR_CORE_UPDATEBUFFERCOMMAND_H_
#define _GEAR_CORE_UPDATEBUFFERCOMMAND_H_

#include "GraphicsCommand.h"

#include <Gear/Resource/BufferView.h>

#include <Gear/Resource/DefaultCBuffer.h>

namespace Gear::Core
{
	class UpdateBufferCommand : public GraphicsCommand, public CommandPool<UpdateBufferCommand>
	{
	public:

		void set(const Resource::UpdateStruct& updateStructParam);

		void execute(GraphicsCommandExecuter& executer) override;

	private:

		Resource::UpdateStruct updateStruct;
	};
}

#endif // !_GEAR_CORE_UPDATEBUFFERCOMMAND_H_

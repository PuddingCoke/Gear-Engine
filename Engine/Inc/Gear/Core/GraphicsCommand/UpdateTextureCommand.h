#ifndef _GEAR_CORE_UPDATETEXTURECOMMAND_H_
#define _GEAR_CORE_UPDATETEXTURECOMMAND_H_

#include "GraphicsCommand.h"

namespace Gear::Core
{
	class UpdateTextureCommand : public GraphicsCommand, public CommandPool<UpdateTextureCommand>
	{
	public:

		void set(const Resource::TextureUpdateDesc& updateDescParam);

		void execute(GraphicsCommandExecuter& executer) override;

	private:

		Resource::TextureUpdateDesc updateDesc;
	};
}

#endif // !_GEAR_CORE_UPDATETEXTURECOMMAND_H_

#ifndef _GEAR_CORE_SETSHADERINDEXTABLECOMMAND_H_
#define _GEAR_CORE_SETSHADERINDEXTABLECOMMAND_H_

#include "GraphicsCommand.h"

namespace Gear
{
	namespace Core
	{

		template<D3D12Core::ShaderType ShaderType>
		class SetShaderIndexTableCommand :
			public GraphicsCommand,
			public CommandPool<SetShaderIndexTableCommand<ShaderType>>
		{
		public:

			void set(const Resource::IndexTableDesc& indexTableDescParam)
			{
				indexTableDesc = indexTableDescParam;
			}

			void execute(GraphicsCommandExecuter& executer) override
			{
				executer.setConstantBuffer<ShaderType>(indexTableDesc.transitionDesc,
				                                       indexTableDesc.gpuAddress);
			}

		private:

			Resource::IndexTableDesc indexTableDesc;
		};

	}
}

#endif // !_GEAR_CORE_SETSHADERINDEXTABLECOMMAND_H_

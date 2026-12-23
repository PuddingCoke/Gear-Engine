#ifndef _GEAR_CORE_SETSHADERRESOURCESCOMMAND_H_
#define _GEAR_CORE_SETSHADERRESOURCESCOMMAND_H_

#include "GraphicsCommand.h"

namespace Gear::Core
{
	template<D3D12Core::ShaderType ShaderType>
	class SetShaderResourcesCommand :
		public GraphicsCommand,
		public CommandPool<SetShaderResourcesCommand<ShaderType>>
	{
	public:

		void set(const uint64_t descPtrOffsetParam,
		         const uint32_t descCountParam,
		         const uint32_t descWriteOffsetParam)
		{
			descPtrOffset = descPtrOffsetParam;

			descCount = descCountParam;

			descWriteOffset = descWriteOffsetParam;
		}

		void execute(GraphicsCommandExecuter& executer) override
		{
			executer.setShaderResources<ShaderType>(descPtrOffset, descCount, descWriteOffset);
		}

	private:

		/// @brief 描述符堆指针偏移量（用于修改根签名为着色器提供的资源）
		uint64_t descPtrOffset;

		/// @brief 描述符数量
		uint32_t descCount;

		/// @brief 描述符对应的根常量槽位起始偏移
		uint32_t descWriteOffset;
	};

	using SetVSResourcesCommand = SetShaderResourcesCommand<D3D12Core::ShaderType::VERTEX>;

	using SetHSResourcesCommand = SetShaderResourcesCommand<D3D12Core::ShaderType::HULL>;

	using SetDSResourcesCommand = SetShaderResourcesCommand<D3D12Core::ShaderType::DOMAIN>;

	using SetGSResourcesCommand = SetShaderResourcesCommand<D3D12Core::ShaderType::GEOMETRY>;

	using SetPSResourcesCommand = SetShaderResourcesCommand<D3D12Core::ShaderType::PIXEL>;

	using SetCSResourcesCommand = SetShaderResourcesCommand<D3D12Core::ShaderType::COMPUTE>;

	using SetASResourcesCommand = SetShaderResourcesCommand<D3D12Core::ShaderType::AMPLIFICATION>;

	using SetMSResourcesCommand = SetShaderResourcesCommand<D3D12Core::ShaderType::MESH>;
}

#endif

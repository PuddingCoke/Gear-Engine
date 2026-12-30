#pragma once

#ifndef _GEAR_CORE_RESOLVESUBRESOURCECOMMAND_H_
#define _GEAR_CORE_RESOLVESUBRESOURCECOMMAND_H_

#include "GraphicsCommand.h"

namespace Gear::Core
{
	class ResolveSubresourceCommand : public GraphicsCommand, public CommandPool<ResolveSubresourceCommand>
	{
	public:

		void set(const Resource::ResolveSubresourceDesc& dstDescParam,
		         const Resource::ResolveSubresourceDesc& srcDescParam);

		void execute(GraphicsCommandExecuter& executer) override;

	private:

		Resource::ResolveSubresourceDesc dstDesc;

		Resource::ResolveSubresourceDesc srcDesc;
	};
}

#endif // !_GEAR_CORE_RESOLVESUBRESOURCECOMMAND_H_

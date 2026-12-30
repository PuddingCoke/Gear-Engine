#include <Gear/Core/GraphicsCommand/ResolveSubresourceCommand.h>

namespace Gear::Core
{
	void ResolveSubresourceCommand::set(const Resource::ResolveSubresourceDesc& dstDescParam,
	                                    const Resource::ResolveSubresourceDesc& srcDescParam)
	{
		dstDesc = dstDescParam;

		srcDesc = srcDescParam;
	}

	void ResolveSubresourceCommand::execute(GraphicsCommandExecuter& executer)
	{
		executer.resolveSubresource(dstDesc, srcDesc);
	}
}

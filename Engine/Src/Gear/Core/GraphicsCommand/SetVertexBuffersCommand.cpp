#include <Gear/Core/GraphicsCommand/SetVertexBuffersCommand.h>

namespace Gear::Core
{

	void SetVertexBuffersCommand::set(const uint64_t vertexBufferDescsPtrOffsetParam,
	                                  const uint64_t vertexBufferViewsPtrOffsetParam,
	                                  const uint32_t numVertexBufferDescsParam,
	                                  const uint32_t startSlotParam)
	{
		vertexBufferDescsPtrOffset = vertexBufferDescsPtrOffsetParam;

		vertexBufferViewsPtrOffset = vertexBufferViewsPtrOffsetParam;

		numVertexBufferDescs = numVertexBufferDescsParam;

		startSlot = startSlotParam;
	}

	void SetVertexBuffersCommand::execute(GraphicsCommandExecuter& executer)
	{
		executer.setVertexBuffers(
			vertexBufferDescsPtrOffset, vertexBufferViewsPtrOffset, numVertexBufferDescs, startSlot);
	}

}

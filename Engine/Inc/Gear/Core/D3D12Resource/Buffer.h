#pragma once

#ifndef _GEAR_CORE_D3D12RESOURCE_BUFFER_H_
#define _GEAR_CORE_D3D12RESOURCE_BUFFER_H_

#include "D3D12ResourceBase.h"

#include "ShaderBindingInfo.h"

namespace Gear::Core::D3D12Resource
{
	CREATESAFETYPE(Buffer);

	class Buffer : public D3D12ResourceBase
	{
	public:

		Buffer() = delete;

		Buffer(const Buffer&) = delete;

		void operator=(const Buffer&) = delete;

		Buffer(const uint64_t size,
		       const bool stateTracking,
		       const D3D12_RESOURCE_FLAGS resFlags,
		       const uint32_t initialState = D3D12_RESOURCE_STATE_COPY_DEST);

		Buffer(const ComPtr<ID3D12Resource>& buffer, const bool stateTracking, const uint32_t initialState);

		Buffer(Buffer&);

		virtual ~Buffer();

		void updateGlobalStates() override;

		void transition(std::vector<D3D12_RESOURCE_BARRIER>& resourceBarriers,
		                std::vector<D3D12ResourceBase*>& pendingResources) override;

		void resolvePendingState(std::vector<D3D12_RESOURCE_BARRIER>& resourceBarriers) override;

		void resetInternalState() override;

		void resetTransitionState() override;

		void resetPendingState() override;

		void setState(const uint32_t state);

		uint64_t getSize() const;

		ShaderBindingInfo& getBindingInfo();

		Buffer* getPeer() const;

		void setPeer(Buffer* const peerParam);

	private:

		//两个缓冲可能同时绑定在同一个槽位上，因此每个缓冲得记住它的同伴是谁，来方便解绑
		Buffer* peer;

		uint64_t size;

		SharedPtr<uint32_t> globalState;

		uint32_t internalState;

		uint32_t transitionState;

		uint32_t pendingState;
		
		ShaderBindingInfo shaderBindingInfo;
	};
}

#endif // !_GEAR_CORE_D3D12RESOURCE_BUFFER_H_

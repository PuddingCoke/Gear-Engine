#pragma once

#ifndef _GEAR_UTILS_BITMASKARRAY_H_
#define _GEAR_UTILS_BITMASKARRAY_H_

#include <array>

#include <bit>

#include <cstdint>

#include <functional>

#include <string_view>

#include <type_traits>

#include <utility>

#include "Log.h"

#include "Math.h"

namespace Gear::Utils
{
	template<typename T, size_t N, size_t SubsetCount = 0>
	class BitmaskArray
	{
		static_assert(N > 0 && N <= 64, "BitmaskArray 的容量必须在 1 到 64 之间");

	public:

		using MaskType = std::conditional_t<
			(N <= 8),
			uint8_t,
			std::conditional_t<(N <= 16), uint16_t, std::conditional_t<(N <= 32), uint32_t, uint64_t>>>;

		using SubsetPredicate = std::function<bool(const T& element)>;

		explicit BitmaskArray(const std::string_view nameParam);

		~BitmaskArray();

		//容器的总元素个数
		static constexpr size_t totalSize();

		//当前的有效元素个数
		size_t size() const;

		bool empty() const;

		//有效的槽位数量是否已达到上限
		bool full() const;

		bool contains(const size_t index) const;

		MaskType getMask() const;

		//检查主位图从 startIndex 开始的 count 个比特位中是否存在 1
		bool hasAnyInRange(const size_t startIndex, const size_t count) const;

		//检查子集位图从 startIndex 开始的 count 个比特位中是否存在 1
		bool hasAnySubsetInRange(const size_t subsetIndex,
		                         const size_t startIndex,
		                         const size_t count) const;

		void set(const size_t index, const T& t);

		void setRange(const size_t startIndex, const T* const values, const size_t count);

		template<size_t M>
		void setRange(const size_t startIndex, const T (&values)[M]);

		//写入最低的空闲槽位，返回写入的槽位索引
		size_t push(const T& t);

		void erase(const size_t index);

		void eraseMask(const MaskType eraseMask);

		void eraseRange(const size_t startIndex, const size_t count);

		void clear();

		const T& operator[](const size_t index) const;

		T& operator[](const size_t index);

		//设置子集位图的判定回调，并对当前已有元素重新计算该子集
		void setSubsetPredicate(const size_t subsetIndex, SubsetPredicate predicate);

		MaskType getSubsetMask(const size_t subsetIndex) const;

		bool inSubset(const size_t subsetIndex, const size_t index) const;

		//重新计算某个已占用槽位的全部子集标记
		void refreshSubsets(const size_t index);

		//按槽位索引从低到高遍历有效元素
		template<typename Fn>
		void forEach(Fn&& fn);

		template<typename Fn>
		void forEach(Fn&& fn) const;

		template<typename Fn>
		void forEachSubset(const size_t subsetIndex, Fn&& fn);

		template<typename Fn>
		void forEachSubset(const size_t subsetIndex, Fn&& fn) const;

		//按槽位索引从低到高扫描连续的有效位段，回调参数为起始槽位和位段长度
		template<typename Fn>
		void forEachRun(Fn&& fn) const;

		template<typename Fn>
		void forEachSubsetRun(const size_t subsetIndex, Fn&& fn) const;

	private:

		void checkSubsetIndex(const size_t subsetIndex) const;

		bool hasAnyBitsInRange(const MaskType bits,
		                       const size_t startIndex,
		                       const size_t count) const;

		void recomputeSubsets(const size_t index);

		template<typename Fn>
		void forEachMask(const MaskType bits, Fn&& fn);

		template<typename Fn>
		void forEachMask(const MaskType bits, Fn&& fn) const;

		template<typename Fn>
		void forEachRunMask(const MaskType bits, Fn&& fn) const;

		std::array<T, N> arr;

		MaskType mask;

		std::array<MaskType, SubsetCount> subsetMasks{};

		std::array<SubsetPredicate, SubsetCount> subsetPredicates;

		std::string_view name;
	};

	template<typename T, size_t N, size_t SubsetCount>
	inline BitmaskArray<T, N, SubsetCount>::BitmaskArray(const std::string_view nameParam) :
		arr(), mask(0), subsetMasks{}, subsetPredicates{}, name(nameParam)
	{
	}

	template<typename T, size_t N, size_t SubsetCount>
	inline BitmaskArray<T, N, SubsetCount>::~BitmaskArray()
	{
	}

	template<typename T, size_t N, size_t SubsetCount>
	inline constexpr size_t BitmaskArray<T, N, SubsetCount>::totalSize()
	{
		return N;
	}

	template<typename T, size_t N, size_t SubsetCount>
	inline size_t BitmaskArray<T, N, SubsetCount>::size() const
	{
		return static_cast<size_t>(std::popcount(mask));
	}

	template<typename T, size_t N, size_t SubsetCount>
	inline bool BitmaskArray<T, N, SubsetCount>::empty() const
	{
		return mask == static_cast<MaskType>(0);
	}

	template<typename T, size_t N, size_t SubsetCount>
	inline bool BitmaskArray<T, N, SubsetCount>::full() const
	{
		return size() == N;
	}

	template<typename T, size_t N, size_t SubsetCount>
	inline bool BitmaskArray<T, N, SubsetCount>::contains(const size_t index) const
	{
		if (index >= N)
		{
			return false;
		}

		const MaskType bit = static_cast<MaskType>(static_cast<MaskType>(1) << index);

		return (mask & bit) != 0;
	}

	template<typename T, size_t N, size_t SubsetCount>
	inline typename BitmaskArray<T, N, SubsetCount>::MaskType
		BitmaskArray<T, N, SubsetCount>::getMask() const
	{
		return mask;
	}

	template<typename T, size_t N, size_t SubsetCount>
	inline bool BitmaskArray<T, N, SubsetCount>::hasAnyInRange(const size_t startIndex,
	                                                          const size_t count) const
	{
		return hasAnyBitsInRange(mask, startIndex, count);
	}

	template<typename T, size_t N, size_t SubsetCount>
	inline bool BitmaskArray<T, N, SubsetCount>::hasAnySubsetInRange(const size_t subsetIndex,
	                                                                 const size_t startIndex,
	                                                                 const size_t count) const
	{
		checkSubsetIndex(subsetIndex);

		return hasAnyBitsInRange(subsetMasks[subsetIndex], startIndex, count);
	}

	template<typename T, size_t N, size_t SubsetCount>
	inline void BitmaskArray<T, N, SubsetCount>::set(const size_t index, const T& t)
	{
		if (index >= N)
		{
			THROWLOG(LOGERROR() << "索引" << index << "越界，" << name << "容器容量为" << N);
		}

		arr[index] = t;

		mask |= static_cast<MaskType>(static_cast<MaskType>(1) << index);

		recomputeSubsets(index);
	}

	template<typename T, size_t N, size_t SubsetCount>
	inline void BitmaskArray<T, N, SubsetCount>::setRange(const size_t startIndex,
	                                                       const T* const values,
	                                                       const size_t count)
	{
		if (startIndex > N || (count != 0 && count > N - startIndex))
		{
			THROWLOG(LOGERROR() << "批量写入区间[" << startIndex << ", " << startIndex + count << ")超出容器"
			                    << name << "容量" << N);
		}

		if (count == 0)
		{
			return;
		}

		if (values == nullptr)
		{
			THROWLOG(LOGERROR() << "批量写入容器" << name << "的数据指针为 nullptr");
		}

		memcpy(arr.data() + startIndex, values, count * sizeof(T));

		for (size_t i = 0; i < count; i++)
		{
			const size_t slot = startIndex + i;

			mask |= static_cast<MaskType>(static_cast<MaskType>(1) << slot);

			recomputeSubsets(slot);
		}
	}

	template<typename T, size_t N, size_t SubsetCount>
	template<size_t M>
	inline void BitmaskArray<T, N, SubsetCount>::setRange(const size_t startIndex,
	                                                       const T (&values)[M])
	{
		setRange(startIndex, values, M);
	}

	template<typename T, size_t N, size_t SubsetCount>
	inline size_t BitmaskArray<T, N, SubsetCount>::push(const T& t)
	{
		if (full())
		{
			THROWLOG(LOGERROR() << "超出容器" << name << N << "的存储上限");
		}

		const MaskType invertedMask = static_cast<MaskType>(~mask);

		const size_t index = Utils::Math::bitScanForward(invertedMask);

		arr[index] = t;

		mask |= static_cast<MaskType>(static_cast<MaskType>(1) << index);

		recomputeSubsets(index);

		return index;
	}

	template<typename T, size_t N, size_t SubsetCount>
	inline void BitmaskArray<T, N, SubsetCount>::erase(const size_t index)
	{
		if (index >= N)
		{
			THROWLOG(LOGERROR() << "索引" << index << "越界，" << name << "容器容量为" << N);
		}

		const MaskType bit = static_cast<MaskType>(static_cast<MaskType>(1) << index);

		const MaskType invertedBit = static_cast<MaskType>(~bit);

		mask &= invertedBit;

		for (size_t i = 0; i < SubsetCount; i++)
		{
			subsetMasks[i] &= invertedBit;
		}
	}

	template<typename T, size_t N, size_t SubsetCount>
	inline void BitmaskArray<T, N, SubsetCount>::eraseMask(const MaskType eraseMask)
	{
		const MaskType invertedMask = static_cast<MaskType>(~eraseMask);

		mask &= invertedMask;

		for (size_t i = 0; i < SubsetCount; i++)
		{
			subsetMasks[i] &= invertedMask;
		}
	}

	template<typename T, size_t N, size_t SubsetCount>
	inline void BitmaskArray<T, N, SubsetCount>::eraseRange(const size_t startIndex,
	                                                       const size_t count)
	{
		if (startIndex > N || (count != 0 && count > N - startIndex))
		{
			THROWLOG(LOGERROR() << "批量移除区间[" << startIndex << ", " << startIndex + count << ")超出容器"
			                    << name << "容量" << N);
		}

		if (count == 0)
		{
			return;
		}

		constexpr size_t maskWidth = sizeof(MaskType) * 8;

		const MaskType rangeMask =
			count >= maskWidth ?
				static_cast<MaskType>(~static_cast<MaskType>(0)) :
				static_cast<MaskType>(
					static_cast<MaskType>((static_cast<MaskType>(1) << count) - static_cast<MaskType>(1))
					<< startIndex);

		const MaskType invertedRangeMask = static_cast<MaskType>(~rangeMask);

		mask &= invertedRangeMask;

		for (size_t i = 0; i < SubsetCount; i++)
		{
			subsetMasks[i] &= invertedRangeMask;
		}
	}

	template<typename T, size_t N, size_t SubsetCount>
	inline void BitmaskArray<T, N, SubsetCount>::clear()
	{
		mask = static_cast<MaskType>(0);

		for (size_t i = 0; i < SubsetCount; i++)
		{
			subsetMasks[i] = static_cast<MaskType>(0);
		}
	}

	template<typename T, size_t N, size_t SubsetCount>
	inline const T& BitmaskArray<T, N, SubsetCount>::operator[](const size_t index) const
	{
		if (!contains(index))
		{
			THROWLOG(LOGERROR() << "索引" << index << "越界或未被占用，无法访问容器" << name);
		}

		return arr[index];
	}

	template<typename T, size_t N, size_t SubsetCount>
	inline T& BitmaskArray<T, N, SubsetCount>::operator[](const size_t index)
	{
		if (!contains(index))
		{
			THROWLOG(LOGERROR() << "索引" << index << "越界或未被占用，无法访问容器" << name);
		}

		return arr[index];
	}

	template<typename T, size_t N, size_t SubsetCount>
	inline void BitmaskArray<T, N, SubsetCount>::setSubsetPredicate(const size_t subsetIndex,
	                                                               SubsetPredicate predicate)
	{
		checkSubsetIndex(subsetIndex);

		subsetPredicates[subsetIndex] = std::move(predicate);

		MaskType subsetMask = static_cast<MaskType>(0);

		MaskType remaining = mask;

		while (remaining != 0)
		{
			const uint32_t index = Utils::Math::bitScanForward(remaining);

			if (subsetPredicates[subsetIndex] && subsetPredicates[subsetIndex](arr[index]))
			{
				subsetMask |= static_cast<MaskType>(static_cast<MaskType>(1) << index);
			}

			remaining &= static_cast<MaskType>(remaining - static_cast<MaskType>(1));
		}

		subsetMasks[subsetIndex] = subsetMask;
	}

	template<typename T, size_t N, size_t SubsetCount>
	inline typename BitmaskArray<T, N, SubsetCount>::MaskType
		BitmaskArray<T, N, SubsetCount>::getSubsetMask(const size_t subsetIndex) const
	{
		checkSubsetIndex(subsetIndex);

		return subsetMasks[subsetIndex];
	}

	template<typename T, size_t N, size_t SubsetCount>
	inline bool BitmaskArray<T, N, SubsetCount>::inSubset(const size_t subsetIndex,
	                                                     const size_t index) const
	{
		checkSubsetIndex(subsetIndex);

		if (index >= N)
		{
			return false;
		}

		const MaskType bit = static_cast<MaskType>(static_cast<MaskType>(1) << index);

		return (subsetMasks[subsetIndex] & bit) != 0;
	}

	template<typename T, size_t N, size_t SubsetCount>
	inline void BitmaskArray<T, N, SubsetCount>::refreshSubsets(const size_t index)
	{
		if (!contains(index))
		{
			THROWLOG(LOGERROR() << "索引" << index << "越界或未被占用，无法刷新容器" << name << "的子集标记");
		}

		recomputeSubsets(index);
	}

	template<typename T, size_t N, size_t SubsetCount>
	template<typename Fn>
	inline void BitmaskArray<T, N, SubsetCount>::forEach(Fn&& fn)
	{
		forEachMask(mask, std::forward<Fn>(fn));
	}

	template<typename T, size_t N, size_t SubsetCount>
	template<typename Fn>
	inline void BitmaskArray<T, N, SubsetCount>::forEach(Fn&& fn) const
	{
		forEachMask(mask, std::forward<Fn>(fn));
	}

	template<typename T, size_t N, size_t SubsetCount>
	template<typename Fn>
	inline void BitmaskArray<T, N, SubsetCount>::forEachSubset(const size_t subsetIndex, Fn&& fn)
	{
		checkSubsetIndex(subsetIndex);

		forEachMask(subsetMasks[subsetIndex], std::forward<Fn>(fn));
	}

	template<typename T, size_t N, size_t SubsetCount>
	template<typename Fn>
	inline void BitmaskArray<T, N, SubsetCount>::forEachSubset(const size_t subsetIndex,
	                                                          Fn&& fn) const
	{
		checkSubsetIndex(subsetIndex);

		forEachMask(subsetMasks[subsetIndex], std::forward<Fn>(fn));
	}

	template<typename T, size_t N, size_t SubsetCount>
	template<typename Fn>
	inline void BitmaskArray<T, N, SubsetCount>::forEachRun(Fn&& fn) const
	{
		forEachRunMask(mask, std::forward<Fn>(fn));
	}

	template<typename T, size_t N, size_t SubsetCount>
	template<typename Fn>
	inline void BitmaskArray<T, N, SubsetCount>::forEachSubsetRun(const size_t subsetIndex,
	                                                             Fn&& fn) const
	{
		checkSubsetIndex(subsetIndex);

		forEachRunMask(subsetMasks[subsetIndex], std::forward<Fn>(fn));
	}

	template<typename T, size_t N, size_t SubsetCount>
	inline void BitmaskArray<T, N, SubsetCount>::checkSubsetIndex(const size_t subsetIndex) const
	{
		if (subsetIndex >= SubsetCount)
		{
			THROWLOG(LOGERROR() << "子集索引" << subsetIndex << "越界，" << name << "容器只有" << SubsetCount
			                    << "个子集位图");
		}
	}

	template<typename T, size_t N, size_t SubsetCount>
	inline bool BitmaskArray<T, N, SubsetCount>::hasAnyBitsInRange(const MaskType bits,
	                                                              const size_t startIndex,
	                                                              const size_t count) const
	{
		if (count == 0 || startIndex >= N)
		{
			return false;
		}

		constexpr size_t maskWidth = sizeof(MaskType) * 8;

		const size_t remaining = N - startIndex;

		const size_t length = count < remaining ? count : remaining;

		const MaskType shifted = static_cast<MaskType>(bits >> startIndex);

		const MaskType rangeMask =
			length >= maskWidth ?
				static_cast<MaskType>(~static_cast<MaskType>(0)) :
				static_cast<MaskType>((static_cast<MaskType>(1) << length) - static_cast<MaskType>(1));

		return (shifted & rangeMask) != 0;
	}

	template<typename T, size_t N, size_t SubsetCount>
	inline void BitmaskArray<T, N, SubsetCount>::recomputeSubsets(const size_t index)
	{
		const MaskType bit = static_cast<MaskType>(static_cast<MaskType>(1) << index);

		const MaskType invertedBit = static_cast<MaskType>(~bit);

		for (size_t i = 0; i < SubsetCount; i++)
		{
			if (subsetPredicates[i] && subsetPredicates[i](arr[index]))
			{
				subsetMasks[i] |= bit;
			}
			else
			{
				subsetMasks[i] &= invertedBit;
			}
		}
	}

	template<typename T, size_t N, size_t SubsetCount>
	template<typename Fn>
	inline void BitmaskArray<T, N, SubsetCount>::forEachMask(const MaskType bits, Fn&& fn)
	{
		MaskType remaining = bits;

		while (remaining != 0)
		{
			const uint32_t index = Utils::Math::bitScanForward(remaining);

			fn(index, arr[index]);

			remaining &= static_cast<MaskType>(remaining - static_cast<MaskType>(1));
		}
	}

	template<typename T, size_t N, size_t SubsetCount>
	template<typename Fn>
	inline void BitmaskArray<T, N, SubsetCount>::forEachMask(const MaskType bits, Fn&& fn) const
	{
		MaskType remaining = bits;

		while (remaining != 0)
		{
			const uint32_t index = Utils::Math::bitScanForward(remaining);

			fn(index, arr[index]);

			remaining &= static_cast<MaskType>(remaining - static_cast<MaskType>(1));
		}
	}

	template<typename T, size_t N, size_t SubsetCount>
	template<typename Fn>
	inline void BitmaskArray<T, N, SubsetCount>::forEachRunMask(const MaskType bits, Fn&& fn) const
	{
		MaskType remaining = bits;

		while (remaining != 0)
		{
			const uint32_t begin = Utils::Math::bitScanForward(remaining);

			const MaskType shifted = static_cast<MaskType>(remaining >> begin);

			const MaskType next = static_cast<MaskType>(shifted + static_cast<MaskType>(1));

			const MaskType invertedNext = static_cast<MaskType>(~next);

			const MaskType trailingRun = static_cast<MaskType>(shifted & invertedNext);

			const uint32_t length = static_cast<uint32_t>(std::popcount(trailingRun));

			fn(begin, length);

			remaining &= static_cast<MaskType>(~static_cast<MaskType>(trailingRun << begin));
		}
	}
}

#endif // !_GEAR_UTILS_BITMASKARRAY_H_

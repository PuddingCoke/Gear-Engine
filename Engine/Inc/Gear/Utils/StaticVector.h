#pragma once

#ifndef _GEAR_UTILS_STATICVECTOR_H_
#define _GEAR_UTILS_STATICVECTOR_H_

#include <algorithm>

#include <array>

#include <string_view>

#include "Log.h"

namespace Gear::Utils
{
	template<typename T, size_t N>
	class StaticVector
	{
	public:

		explicit StaticVector(const std::string_view nameParam);

		~StaticVector();

		//每个元素的字节大小
		static size_t elementByteSize();

		//当前的元素个数
		size_t size() const;

		//容器的总元素个数
		static size_t totalSize();

		//当前的字节大小
		size_t byteSize() const;

		//容器的总字节大小
		static size_t totalByteSize();

		void assign(const T* const begin, const T* const end);

		void push(const T& t);

		void set(const size_t index, const T& t);

		void pop();

		void clear();

		const T* data() const;

		const T* begin() const;

		const T* end() const;

		T* begin();

		T* end();

		T& front();

		T& back();

		const T& back() const;

		const T& operator[](const size_t index) const;

		T& operator[](const size_t index);

		const size_t* getSizePtr() const;

	private:

		std::array<T, N> arr;

		size_t idx;

		std::string_view name;
	};

	template<typename T, size_t N>
	inline StaticVector<T, N>::StaticVector(const std::string_view nameParam) :
		arr(), idx(0ull), name(nameParam)
	{
	}

	template<typename T, size_t N>
	inline StaticVector<T, N>::~StaticVector()
	{
	}

	template<typename T, size_t N>
	inline size_t StaticVector<T, N>::elementByteSize()
	{
		return sizeof(T);
	}

	template<typename T, size_t N>
	inline size_t StaticVector<T, N>::size() const
	{
		return idx;
	}

	template<typename T, size_t N>
	inline size_t StaticVector<T, N>::totalSize()
	{
		return N;
	}

	template<typename T, size_t N>
	inline size_t StaticVector<T, N>::byteSize() const
	{
		return size() * elementByteSize();
	}

	template<typename T, size_t N>
	inline size_t StaticVector<T, N>::totalByteSize()
	{
		return totalSize() * elementByteSize();
	}

	template<typename T, size_t N>
	inline void StaticVector<T, N>::assign(const T* const begin, const T* const end)
	{
		if (begin > end)
		{
			THROWLOG(LOGERROR() << "起始位置大于结束位置");
		}

		const size_t count = static_cast<size_t>(end - begin);

		if (count > N)
		{
			THROWLOG(LOGERROR() << "元素数量" << count << "超出容器" << name << N << "的存储上限");
		}

		std::copy(begin, end, arr.begin());

		idx = count;
	}

	template<typename T, size_t N>
	inline void StaticVector<T, N>::push(const T& t)
	{
		if (idx >= N)
		{
			THROWLOG(LOGERROR() << "超出容器" << name << N << "的存储上限");
		}

		arr[idx++] = t;
	}

	template<typename T, size_t N>
	inline void StaticVector<T, N>::set(const size_t index, const T& t)
	{
		if (index >= size())
		{
			THROWLOG(LOGERROR() << "索引" << index << "越界，" << name << "容器当前大小为" << size());
		}

		arr[index] = t;
	}

	template<typename T, size_t N>
	inline void StaticVector<T, N>::pop()
	{
		if (idx == 0)
		{
			THROWLOG(LOGERROR() << "容器" << name << "为空");
		}

		idx--;
	}

	template<typename T, size_t N>
	inline void StaticVector<T, N>::clear()
	{
		idx = 0ull;
	}

	template<typename T, size_t N>
	inline const T* StaticVector<T, N>::data() const
	{
		return arr.data();
	}

	template<typename T, size_t N>
	inline const T* StaticVector<T, N>::begin() const
	{
		return arr.data();
	}

	template<typename T, size_t N>
	inline const T* StaticVector<T, N>::end() const
	{
		return arr.data() + idx;
	}

	template<typename T, size_t N>
	inline T* StaticVector<T, N>::begin()
	{
		return arr.data();
	}

	template<typename T, size_t N>
	inline T* StaticVector<T, N>::end()
	{
		return arr.data() + idx;
	}

	template<typename T, size_t N>
	inline T& StaticVector<T, N>::front()
	{
		if (idx == 0ull)
		{
			THROWLOG(LOGERROR() << "无法获取容器" << name << "的起始元素");
		}

		return arr[0];
	}

	template<typename T, size_t N>
	inline T& StaticVector<T, N>::back()
	{
		if (idx == 0ull)
		{
			THROWLOG(LOGERROR() << "无法获取容器" << name << "的末尾元素");
		}

		return arr[idx - 1ull];
	}

	template<typename T, size_t N>
	inline const T& StaticVector<T, N>::back() const
	{
		if (idx == 0ull)
		{
			THROWLOG(LOGERROR() << "无法获取容器" << name << "的末尾元素");
		}

		return arr[idx - 1ull];
	}

	template<typename T, size_t N>
	inline const T& StaticVector<T, N>::operator[](const size_t index) const
	{
		if (index >= size())
		{
			THROWLOG(LOGERROR() << "索引" << index << "越界，" << name << "容器当前大小为" << size());
		}

		return arr[index];
	}

	template<typename T, size_t N>
	inline T& StaticVector<T, N>::operator[](const size_t index)
	{
		if (index >= size())
		{
			THROWLOG(LOGERROR() << "索引" << index << "越界，" << name << "容器当前大小为" << size());
		}

		return arr[index];
	}

	template<typename T, size_t N>
	inline const size_t* StaticVector<T, N>::getSizePtr() const
	{
		return &idx;
	}
}

#endif // !_GEAR_UTILS_STATICVECTOR_H_

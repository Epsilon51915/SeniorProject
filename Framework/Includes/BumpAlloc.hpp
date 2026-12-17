#pragma once
#include <RenderCoreV2.hpp>

namespace core
{
	class BumpAllocator
	{
	public:
		static const uint64_t alignment = 16;

		explicit BumpAllocator(GpuCpuRange<byte> passStorage) noexcept;

		// Operator methods
		BumpAllocator& operator=(const BumpAllocator& other) = delete;
		BumpAllocator& operator=(BumpAllocator& other) noexcept;

		[[nodiscard]] GpuCpuRange<byte> allocate(uint64_t size) noexcept;

		template <typename T>
		[[nodiscard]] GpuCpuRange<T> allocate(uint64_t count = 1) noexcept
		{
			const GpuCpuRange<byte> allocation = allocate(count * sizeof(T));
			return { .cpu = reinterpret_cast<T*>(allocation.cpu), .gpu = reinterpret_cast<T*>(allocation.gpu), .size = allocation.size };
		}

		void reset() noexcept;
		
	private:
		GpuCpuRange<byte> storage = {};
		alignas(8) uint64_t offset = 0;
	};
}// core
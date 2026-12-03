#pragma once
#include "RenderCoreV2.hpp"

#if defined(_MSC_VER) && !defined(__clang__)
#include <intrin.h>
#endif

// TODO: Research on what ANY of this means

namespace core
{
	inline uint64_t bufferAtomicLoad(const uint64_t* value, bool acquire = false) noexcept
	{
#if defined(_MSC_VER) && !defined(__clang__)
		// The MSVC backend targets x86-64, where aligned 64-bit accesses need only compiler ordering.
		const uint64_t result = *reinterpret_cast<const volatile uint64_t*>(value);
		if (acquire) _ReadWriteBarrier();
		return result;
#else
		return __atomic_load_n(value, acquire ? __ATOMIC_ACQUIRE : __ATOMIC_RELAXED);
#endif
	}

	inline void bufferAtomicFence(bool release) noexcept
	{
#if defined(_MSC_VER) && !defined(__clang__)
		(void)release;
		_ReadWriteBarrier();
#else
		__atomic_thread_fence(release ? __ATOMIC_RELEASE : __ATOMIC_ACQUIRE);
#endif
	}

	struct BufferRecord
	{
		uint64_t base = 0;
		uint64_t size = 0;
		uint64_t buffer = 0;
	};
	struct BufferAddressMap
	{
		BufferRecord records[64] = {};
		uint64_t indices[64] = {};
		uint64_t sequence = 0;
		uint64_t count = 0;
		uint64_t occupied = 0;


		uint64_t resolve(GpuRange range, uint64_t* offset) const noexcept
		{
			const uint64_t address = reinterpret_cast<uintptr_t>(range.gpu);

			for (;;)
			{
				const uint64_t previous = bufferAtomicLoad(&sequence, true);
				if (previous & 1) continue;
				uint32_t first = 0;
				uint32_t last = static_cast<uint32_t>(bufferAtomicLoad(&count));
				while (first < last)
				{
					const uint32_t middle = first + (last - first) / 2;
					const BufferRecord* record = &records[bufferAtomicLoad(&indices[middle])];
					if (bufferAtomicLoad(&record->base) <= address) { first = middle + 1; }
					else { last = middle; }
				}

				uint64_t base = 0;
				uint64_t size = 0;
				uint64_t buffer = 0;
				if (first)
				{
					const BufferRecord* record = &records[bufferAtomicLoad(&indices[first - 1])];
					base = bufferAtomicLoad(&record->base);
					size = bufferAtomicLoad(&record->size);
					buffer = bufferAtomicLoad(&record->buffer);
				}
				bufferAtomicFence(false);

				if (bufferAtomicLoad(&sequence) != previous) continue;
				// TODO:  assert(first && address >= base && address - base <= size && range.size <= size - (address - base));
				(void)size;
				*offset = address - base;
				return buffer;
			}
		}
	};
}
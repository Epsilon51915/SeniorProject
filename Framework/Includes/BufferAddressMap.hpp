#pragma once
#include <RenderCoreV2.hpp>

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

	inline void bufferAtomicStore(uint64_t* destination, uint64_t value, bool release = false) noexcept
	{
#if defined(_MSC_VER) && !defined(__clang__)
		if (release) _ReadWriteBarrier();
		*reinterpret_cast<volatile uint64_t*>(destination) = value;
#else
		__atomic_store_n(destination, value, release ? __ATOMIC_RELEASE : __ATOMIC_RELAXED);
#endif
	}

	inline bool bufferAtomicExchange(uint64_t* destination, uint64_t* expected, uint64_t value) noexcept
	{
#if defined(_MSC_VER) && !defined(__clang__)
		const uint64_t previous = static_cast<uint64_t>(_InterlockedCompareExchange64(reinterpret_cast<volatile long long*>(destination),
			static_cast<long long>(value), static_cast<long long>(*expected)));
		if (previous == *expected) return true;
		*expected = previous;
		return false;
#else
		return __atomic_compare_exchange_n(destination, expected, value, false, __ATOMIC_ACQ_REL, __ATOMIC_RELAXED);
#endif
	}

	inline uint32_t countTrailingZeros(uint32_t value) noexcept
	{
		if (value == 0) return 32;
#if defined(_MSC_VER) && !defined(__clang__)
		unsigned long index;
		_BitScanForward(&index, value);
		return index;
#else
		return static_cast<uint32>(__builtin_ctz(value));
#endif
	}

	inline uint32_t popcount(uint32_t value) noexcept
	{
		// Keep the core library usable on x86-64 CPUs without POPCNT.
		value -= (value >> 1) & 0x55555555u;
		value = (value & 0x33333333u) + ((value >> 2) & 0x33333333u);
		value = (value + (value >> 4)) & 0x0f0f0f0fu;
		return (value * 0x01010101u) >> 24;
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

		uint64_t beginUpdate() noexcept
		{
			uint64_t previous = bufferAtomicLoad(&sequence);
			for (;;)
			{
				if (!(previous & 1) && bufferAtomicExchange(&sequence, &previous, previous + 1))
				{
					// Readers observing changed metadata must also observe this writer's odd sequence.
					bufferAtomicFence(true);
					return previous;
				}
				previous = bufferAtomicLoad(&sequence);
			}
		}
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
		BufferRecord* insert(uint64_t base, uint64_t size, uint64_t buffer) noexcept
		{
			const uint64_t previous = beginUpdate();
			//assert(occupied != ~uint64_t{ 0 });
			const uint32_t slot = static_cast<uint32_t>(~occupied) ? countTrailingZeros(static_cast<uint32_t>(~occupied))
				: 32 + countTrailingZeros(static_cast<uint32_t>(~occupied >> 32));
			occupied |= uint64_t{ 1 } << slot;
			bufferAtomicStore(&records[slot].base, base);
			bufferAtomicStore(&records[slot].size, size);
			bufferAtomicStore(&records[slot].buffer, buffer);
			uint64_t index = bufferAtomicLoad(&count);
			bufferAtomicStore(&count, index + 1);
			while (index && bufferAtomicLoad(&records[bufferAtomicLoad(&indices[index - 1])].base) > base)
			{
				bufferAtomicStore(&indices[index], bufferAtomicLoad(&indices[index - 1]));
				--index;
			}
			bufferAtomicStore(&indices[index], slot);
			bufferAtomicStore(&sequence, previous + 2, true);
			return &records[slot];
		}
		void remove(BufferRecord* record) noexcept
		{
			const uint64_t previous = beginUpdate();
			const uint64_t size = bufferAtomicLoad(&count);
			uint64_t index = 0;
			while (index < size && &records[bufferAtomicLoad(&indices[index])] != record) ++index;
			assert(index < size);
			for (; index + 1 < size; ++index) bufferAtomicStore(&indices[index], bufferAtomicLoad(&indices[index + 1]));
			bufferAtomicStore(&count, size - 1);
			occupied &= ~(uint64_t{ 1 } << (record - records));
			bufferAtomicStore(&sequence, previous + 2, true);
		}
	};
}
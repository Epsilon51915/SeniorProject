#include "BumpAlloc.hpp"

namespace core 
{
	// TODO: add assertion for all methods
	byte* offsetPointer(byte* pointer, uint64_t offset) noexcept
	{
		if (!pointer) { return nullptr; }
		return reinterpret_cast<byte*>(reinterpret_cast<uintptr_t>(pointer) + offset);
	}



	BumpAllocator::BumpAllocator(GpuCpuRange<byte> passStorage) noexcept
		: storage(passStorage)
	{
		// TODO: add assertion checks here
	}

	BumpAllocator& BumpAllocator::operator=(BumpAllocator& other) noexcept
	{
		if (this == &other) { return *this; }

		storage = other.storage;
		offset = other.offset;
		// I am gussing this is reset in order to prevent duplicating data
		other.storage = {};
		other.offset = 0;
		return *this;
	}

	GpuCpuRange<byte> BumpAllocator::allocate(uint64_t size) noexcept
	{
		if (size > storage.size - offset) { return {}; }

		const GpuCpuRange<byte> alloc
		{
			.cpu = offsetPointer(storage.cpu, offset),
			.gpu = offsetPointer(storage.gpu, offset),
			.size = size,
		};
		const uint64_t remaningStorage = storage.size - offset;
		const uint64_t alignedSize = (size + alignment - 1) & ~(alignment - 1);
		offset += alignedSize < remaningStorage ? alignedSize : remaningStorage;
		return alloc;
	}
	void BumpAllocator::reset() noexcept
	{
		offset = 0;
	}
} // Core
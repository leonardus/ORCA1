#include "mem.h"

Mem::StackAllocator::StackAllocator(void* beginning, size_t size, const char* name) {
	if (((u32)beginning % 32 != 0) || size % 32 != 0) {
		OSHalt("Stack allocator was not aligned to 32B.");
	}
	this->beginning = beginning;
	this->headLeft = beginning;
	this->headRight = (void*)((u32)beginning + size);
	this->size = size;
	OSReport("Stack allocator [%s] ready (%u kB)\n", name, size / 1000);
}

void* Mem::StackAllocator::alloc(size_t size, StackSide side) {
	size = OSRoundUp32B(size);
	void* addr;
	if (side == STACK_SIDE_LEFT) {
		addr = this->headLeft;
		u8* newTop = (u8*)this->headLeft + size;
		if (newTop > this->headRight) {
			OSHalt("Left side of stack ran out of memory.");
		}
		this->headLeft = (void*)newTop;
	} else if (side == STACK_SIDE_RIGHT) {
		u8* newTop = (u8*)this->headRight - size;
		if (newTop < this->headLeft) {
			OSHalt("Right side of stack ran out of memory.");
		}
		this->headRight = (void*)newTop;
		addr = this->headRight;
	}
	if ((u32)addr % 32 != 0) {
		OSHalt("Address not 32B aligned.");
	}
	return addr;
}

void Mem::StackAllocator::freeTo(void* addr, StackSide side) {
	if ((u32)addr % 32 != 0) {
		OSReport("!! WARNING !! Tried to free stack to a memory address that is "
		         "not 32B aligned. Auto rounding.\n");
		if (side == STACK_SIDE_LEFT) {
			addr = (void*)OSRoundDown32B(addr);
		} else if (side == STACK_SIDE_RIGHT) {
			addr = (void*)OSRoundUp32B(addr);
		}
	}
	if (side == STACK_SIDE_LEFT) {
		if ((u8*)addr > (u8*)this->headLeft) {
			OSHalt("Tried to free left side of stack past current head");
		}
		if ((u8*)addr < (u8*)this->beginning) {
			OSHalt("Tried to free left side of stack before beginning");
		}
		this->headLeft = addr;
	} else if (side == STACK_SIDE_RIGHT) {
		if ((u8*)addr < (u8*)this->headRight) {
			OSHalt("Tried to free right side of stack before current head");
		}
		if ((u8*)addr > (u8*)this->beginning + this->size) {
			OSHalt("Tried to free right side of stack past end");
		}
		this->headRight = addr;
	}
}

void Mem::StackAllocator::free(size_t size, StackSide side) {
	size = OSRoundUp32B(size);
	if (side == STACK_SIDE_LEFT) {
		this->freeTo((void*)((u8*)this->headLeft - size), STACK_SIDE_LEFT);
	} else if (side == STACK_SIDE_RIGHT) {
		this->freeTo((void*)((u8*)this->headRight + size), STACK_SIDE_RIGHT);
	}
}

void Mem::StackAllocator::clear(StackSide side) {
	if (side == STACK_SIDE_LEFT || side == STACK_SIDE_BOTH) {
		this->headLeft = this->beginning;
	}
	if (side == STACK_SIDE_RIGHT || side == STACK_SIDE_BOTH) {
		this->headRight = (void*)((u32)this->beginning + this->size);
	}
}

void* Mem::StackAllocator::getTop(StackSide side) {
	if (side == STACK_SIDE_LEFT) {
		return this->headLeft;
	} else if (side == STACK_SIDE_RIGHT) {
		return this->headRight;
	}
}

void* Mem::arenaAlloc(size_t size) {
	size = OSRoundUp32B(size);
	void* addr = OSGetArenaLo();
	OSSetArenaLo((void*)((u8*)OSGetArenaLo() + size));
	return addr;
}

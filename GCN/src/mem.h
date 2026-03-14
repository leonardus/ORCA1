#include <stddef.h>
#include <dolphin.h>

typedef enum { STACK_SIDE_LEFT, STACK_SIDE_RIGHT, STACK_SIDE_BOTH } StackSide;

namespace Mem {
class StackAllocator {
  public:
	StackAllocator(void* beginning, size_t size, const char* name);
	void* alloc(size_t bytes, StackSide side);
	void freeTo(void* addr, StackSide side);
	void free(size_t size, StackSide side);
	void clear(StackSide side);
	void* getTop(StackSide side);

  private:
	size_t size;
	void* beginning;
	void* headLeft;
	void* headRight;
};
void* arenaAlloc(size_t size);
} // namespace Mem

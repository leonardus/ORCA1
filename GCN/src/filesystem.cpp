#include "filesystem.h"
#include "mem.h"

extern Mem::StackAllocator* g_stackMRAM;

File::File(const char* filename) {
	DVDFileInfo info;
	u32 sz;
	void* buffer;

	s32 entrynum = DVDConvertPathToEntrynum(filename);
	if (entrynum == -1) {
		OSReport("WARNING: File not found: %s\n", filename);
		OSHalt("Failed to read file.");
	}

	DVDFastOpen(entrynum, &info);
	sz = DVDGetLength(&info);
	buffer = g_stackMRAM->alloc(sz, STACK_SIDE_RIGHT);
	DVDRead(&info, buffer, OSRoundUp32B(sz), 0);

	this->size = sz;
	this->contents = buffer;
	this->name = filename;
}

size_t File::getSize(void) const { return this->size; }
void* File::getContents(void) const { return this->contents; }
const char* File::getName(void) const { return this->name; }

bool Filesystem::exists(const char* filename) { return DVDConvertPathToEntrynum(filename) != -1; }

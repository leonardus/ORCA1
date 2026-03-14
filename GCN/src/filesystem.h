#include <dolphin.h>
#include "stdlib.h"

class File {
  public:
	File(const char* filename);
	size_t getSize(void) const;
	void* getContents(void) const;
	const char* getName(void) const;

  private:
	size_t size;
	void* contents;
	const char* name;
};

namespace Filesystem {
bool exists(const char* filename);
}

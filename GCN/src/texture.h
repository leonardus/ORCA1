#include <stdlib.h>
#include <dolphin.h>
#include "filesystem.h"

class Texture {
  public:
	Texture(const File& file);
	Texture(const char* filename);
	Texture(void* buffer);
	GXTexObj* getTexObj(void) const;
	u16 getWidth(void) const;
	u16 getHeight(void) const;

  private:
	void init(const u8* buffer);

	GXTexObj texObj;
	GXTexFmt texFmt;
	u16 width, height;
	size_t texDataSize;
	u8* texData;
};

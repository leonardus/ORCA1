#include <string.h>
#include "texture.h"
#include "mem.h"

extern Mem::StackAllocator* g_stackMRAM;

void Texture::init(const u8* buffer) {
	switch (buffer[3]) {
	case 8:
		this->texFmt = GX_TF_RGBA8;
		break;
	case 9:
		this->texFmt = GX_TF_CMPR;
		break;
	}
	memcpy(&(this->width), (void*)(buffer + 4), sizeof(u16));
	memcpy(&(this->height), (void*)(buffer + 6), sizeof(u16));
	memcpy(&(this->texDataSize), (void*)(buffer + 8), sizeof(size_t));

	this->texData = (u8*)g_stackMRAM->alloc(this->texDataSize, STACK_SIDE_LEFT);
	memcpy(this->texData, (void*)(buffer + 12), this->texDataSize);
	DCFlushRange(this->texData, this->texDataSize);

	GXInitTexObj(&(this->texObj), this->texData, this->width, this->height, this->texFmt, GX_CLAMP, GX_CLAMP, GX_FALSE);
}

Texture::Texture(const File& file) { this->init((u8*)file.getContents()); }

Texture::Texture(const char* filename) {
	void* freeTo = g_stackMRAM->getTop(STACK_SIDE_RIGHT);
	File file(filename);
	this->init((u8*)file.getContents());
	g_stackMRAM->freeTo(freeTo, STACK_SIDE_RIGHT);
}

Texture::Texture(void* buffer) { this->init((u8*)buffer); }

GXTexObj* Texture::getTexObj(void) const { return (GXTexObj*)&(this->texObj); }

u16 Texture::getWidth(void) const { return this->width; }
u16 Texture::getHeight(void) const { return this->height; }

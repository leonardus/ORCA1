#include <dolphin.h>
#include <cstring>
#include "bindings.h"
#include "scripting.h"

static struct RawBuffer {
	void* addr;
	std::size_t sz;
};

static void rawbuf_onCreateInstance(void* instance, void* fileData, std::size_t nb) {
	void* buffer = OSAlloc(nb);
	((RawBuffer*)instance)->addr = buffer;
	((RawBuffer*)instance)->sz = nb;
	std::memcpy(buffer, fileData, nb);
}

static int rawbuf_onCreateUserdata(lua_State* L) {
	RawBuffer* ud = (RawBuffer*)lua_touserdata(L, 2);
	lua_pushlstring(L, (char*)ud->addr, ud->sz);
	OSFree(ud->addr);

	return 1;
}

int luaopen_rawbuf(lua_State* L) {
	const AssetDescriptor moduleDescriptor = {
	    "RawBuffer",
	    AssetDescriptor::DESTINATION_MRAM,
	    sizeof(RawBuffer),
	    rawbuf_onCreateInstance,
	    rawbuf_onCreateUserdata,
	};
	registerAssetDescriptor(L, moduleDescriptor);

	lua_pushnil(L);
	return 1;
}

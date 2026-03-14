#include <dolphin.h>
#include <cstring>
#include "bindings.h"
#include "scripting.h"

static struct LuaModule {
	void* addr;
	std::size_t sz;
};

static void module_onCreateInstance(void* instance, void* fileData, std::size_t nb) {
	void* buffer = OSAlloc(nb);
	((LuaModule*)instance)->addr = buffer;
	((LuaModule*)instance)->sz = nb;
	std::memcpy(buffer, fileData, nb);
}

static int module_onCreateUserdata(lua_State* L) {
	const char* filename = lua_tostring(L, 1);
	LuaModule* ud = (LuaModule*)lua_touserdata(L, 2);
	luaL_loadbuffer(L, (char*)ud->addr, ud->sz, filename);
	OSFree(ud->addr);
	lua_call(L, 0, 1);

	return 1;
}

int luaopen_module(lua_State* L) {
	const AssetDescriptor moduleDescriptor = {
	    "LuaModule",
	    AssetDescriptor::DESTINATION_MRAM,
	    sizeof(LuaModule),
	    module_onCreateInstance,
	    module_onCreateUserdata,
	};
	registerAssetDescriptor(L, moduleDescriptor);

	lua_pushnil(L);
	return 1;
}

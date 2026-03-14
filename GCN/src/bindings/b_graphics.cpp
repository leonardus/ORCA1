#include <new>
#include "bindings.h"
#include "render.h"

static const luaL_Reg graphicslib_f[] = {{NULL, NULL}};

int luaopen_graphics(lua_State* L) {
	luaL_newlib(L, graphicslib_f);
	return 1;
}

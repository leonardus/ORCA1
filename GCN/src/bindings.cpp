#include "lua/lua.h"
#include "lua/lauxlib.h"
#include "lua/lualib.h"
#include "bindings.h"

void registerProperties(lua_State* L, void* regkey, const PropertyMap* pm) {
	lua_newtable(L);
	for (pm = pm; pm->lname; pm++) {
		lua_pushinteger(L, pm->cname);
		lua_setfield(L, -2, pm->lname);
	}
	lua_rawsetp(L, LUA_REGISTRYINDEX, regkey);
}

lua_Integer getProperty(lua_State* L, void* regkey, lua_Integer index) {
	lua_rawgetp(L, LUA_REGISTRYINDEX, regkey);
	lua_pushvalue(L, index); // property name
	lua_gettable(L, -2);     // registry[tname][property name]
	if (lua_isinteger(L, -1) == 0)
		luaL_argerror(L, 2, "no such property");
	lua_Integer property = lua_tointeger(L, -1);
	lua_pop(L, 2);
	return property;
}

static const luaL_Reg bindinglibs[] = {{"Vector2", luaopen_vec2},        {"Vector3", luaopen_vec3},
                                       {"Mesh", luaopen_mesh},           {"Texture", luaopen_texture},
                                       {"Sound", luaopen_sound},         {"Voice", luaopen_voice},
                                       {"Animation", luaopen_animation}, {"AnimationPlayer", luaopen_animationplayer},
                                       {"Model", luaopen_model},         {"Graphics", luaopen_graphics},
                                       {"Input", luaopen_input},         {"Camera", luaopen_camera},
                                       {"UIElem", luaopen_uielem},       {"Module", luaopen_module},
                                       {"RawBuffer", luaopen_rawbuf},    {"Color", luaopen_color},
                                       {"Lighting", luaopen_lighting},   {NULL, NULL}};

void openAllBindings(lua_State* L) {
	const luaL_Reg* lib;
	for (lib = bindinglibs; lib->func; lib++) {
		luaL_requiref(L, lib->name, lib->func, 1);
		lua_pop(L, 1);
	}
}

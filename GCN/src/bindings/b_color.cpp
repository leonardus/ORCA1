#include <new>
#include <cstring>
#include <dolphin.h>
#include "bindings.h"
#include "scripting.h"

static enum { COLOR_R, COLOR_G, COLOR_B, COLOR_A } ColorProperties;

static u8 checkComponent(lua_State* L, int arg) {
	const int component = luaL_checknumber(L, arg);
	if (component < 0 || component > 255)
		luaL_argerror(L, arg, "Color components must be within range 0 <= component <= 255");
	return (u8)component;
}

int color_new(lua_State* L) {
	GXColor* ud = (GXColor*)lua_newuserdatauv(L, sizeof(GXColor), 1);
	luaL_setmetatable(L, "Color");

	ud->r = 0;
	ud->g = 0;
	ud->b = 0;
	ud->a = 0;

	return 1;
}

void color_new(lua_State* L, GXColor color) {
	GXColor* ud = (GXColor*)lua_newuserdatauv(L, sizeof(GXColor), 1);
	luaL_setmetatable(L, "Color");
	std::memcpy(ud, &color, sizeof(GXColor));
}

static int color_fromRGBA(lua_State* L) {
	const u8 r = checkComponent(L, 1);
	const u8 g = checkComponent(L, 2);
	const u8 b = checkComponent(L, 3);
	const u8 a = checkComponent(L, 4);
	GXColor* ud = (GXColor*)lua_newuserdatauv(L, sizeof(GXColor), 1);
	luaL_setmetatable(L, "Color");
	ud->r = r;
	ud->g = g;
	ud->b = b;
	ud->a = a;

	return 1;
}

static int color_index(lua_State* L) {
	GXColor* ud = (GXColor*)luaL_checkudata(L, 1, "Color");
	lua_Integer property = getProperty(L, &ColorProperties, 2);

	switch (property) {
	case COLOR_R:
		lua_pushinteger(L, ud->r);
		break;
	case COLOR_G:
		lua_pushinteger(L, ud->g);
		break;
	case COLOR_B:
		lua_pushinteger(L, ud->b);
		break;
	case COLOR_A:
		lua_pushinteger(L, ud->a);
		break;
	}

	return 1;
}

static int color_newindex(lua_State* L) {
	GXColor* ud = (GXColor*)luaL_checkudata(L, 1, "Color");
	lua_Integer property = getProperty(L, &ColorProperties, 2);
	const u8 component = checkComponent(L, 3);

	switch (property) {
	case COLOR_R:
		ud->r = component;
		break;
	case COLOR_G:
		ud->g = component;
		break;
	case COLOR_B:
		ud->b = component;
		break;
	case COLOR_A:
		ud->a = component;
		break;
	default:
		luaL_argerror(L, 2, "no such property");
	}

	return 0;
}

static const luaL_Reg color_f[] = {{"new", color_new}, {"fromRGBA", color_fromRGBA}, {NULL, NULL}};

int luaopen_color(lua_State* L) {
	static const PropertyMap properties[] = {
	    {"R", COLOR_R}, {"G", COLOR_G}, {"B", COLOR_B}, {"A", COLOR_A}, {NULL, NULL}};
	registerProperties(L, &ColorProperties, properties);

	luaL_newmetatable(L, "Color");
	lua_pushcfunction(L, color_index);
	lua_setfield(L, -2, "__index");
	lua_pushcfunction(L, color_newindex);
	lua_setfield(L, -2, "__newindex");

	luaL_newlib(L, color_f);

	return 1;
}

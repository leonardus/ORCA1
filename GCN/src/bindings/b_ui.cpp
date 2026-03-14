#include <new>
#include "bindings.h"
#include "render.h"

static enum { UIELEM_SIZE, UIELEM_POS, UIELEM_TEXTURE } UIElemProperties;

static int uielem_new(lua_State* L) {
	Texture* texture = (Texture*)luaL_checkudata(L, 1, "Texture");

	UIElemUD* ud = (UIElemUD*)lua_newuserdatauv(L, sizeof(UIElemUD), 1);
	lua_pushvalue(L, 1);
	ud->ref_texture = luaL_ref(L, LUA_REGISTRYINDEX);
	luaL_setmetatable(L, "UIElem");
	new (ud) UIElem(texture);

	return 1;
}

static int uielem_gc(lua_State* L) {
	UIElemUD* ud = (UIElemUD*)luaL_checkudata(L, 1, "UIElem");
	luaL_unref(L, LUA_REGISTRYINDEX, ud->ref_texture);

	return 0;
}

static int uielem_index(lua_State* L) {
	UIElem* elem = (UIElem*)luaL_checkudata(L, 1, "UIElem");
	const lua_Integer property = getProperty(L, &UIElemProperties, 2);

	switch (property) {
	case UIELEM_SIZE:
		vec2_new(L, &elem->size);
		break;
	case UIELEM_POS:
		vec2_new(L, &elem->position);
		break;
	case UIELEM_TEXTURE:
		lua_rawgeti(L, LUA_REGISTRYINDEX, ((UIElemUD*)elem)->ref_texture);
		break;
	default:
		luaL_argerror(L, 2, "no such property");
	}

	return 1;
}

static int uielem_newindex(lua_State* L) {
	UIElem* elem = (UIElem*)luaL_checkudata(L, 1, "UIElem");
	const lua_Integer property = getProperty(L, &UIElemProperties, 2);

	switch (property) {
	case UIELEM_SIZE:
		elem->size = *(Geo::Vector2*)luaL_checkudata(L, 3, "Vector2");
		break;
	case UIELEM_POS:
		elem->position = *(Geo::Vector2*)luaL_checkudata(L, 3, "Vector2");
		break;
	case UIELEM_TEXTURE:
		UIElemUD* ud = (UIElemUD*)elem;
		luaL_unref(L, LUA_REGISTRYINDEX, ud->ref_texture);
		elem->texture = (Texture*)luaL_checkudata(L, 3, "Texture");
		lua_pushvalue(L, -1);
		ud->ref_texture = luaL_ref(L, LUA_REGISTRYINDEX);
		break;
	default:
		luaL_argerror(L, 2, "no such property");
	}

	return 1;
}

int luaopen_uielem(lua_State* L) {
	static const PropertyMap properties[] = {
	    {"Size", UIELEM_SIZE}, {"Position", UIELEM_POS}, {"Texture", UIELEM_TEXTURE}, {NULL, NULL}};
	registerProperties(L, &UIElemProperties, properties);

	luaL_newmetatable(L, "UIElem");
	lua_pushcfunction(L, uielem_index);
	lua_setfield(L, -2, "__index");
	lua_pushcfunction(L, uielem_newindex);
	lua_setfield(L, -2, "__newindex");
	lua_pushcfunction(L, uielem_gc);
	lua_setfield(L, -2, "__gc");

	lua_pushcfunction(L, uielem_new);

	return 1;
}

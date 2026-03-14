#include <new>
#include <dolphin.h>
#include "bindings.h"
#include "render.h"
#include "scripting.h"

static const std::size_t MAX_LIGHTS = 8;
static const char* LIGHTTABLE_REGNAME = "LIGHTING_LightTable";
static const char* TOGGLE_REGNAME = "LIGHTING_Enabled";
static const GXLightID maskMap[] = {
    GX_LIGHT0, GX_LIGHT1, GX_LIGHT2, GX_LIGHT3, GX_LIGHT4,
    GX_LIGHT5, GX_LIGHT6, GX_LIGHT7}; /* this is to map the light id 0-7 to its corresponding mask to get OR'd for
                                         the final mask */

static struct Light {
	GXLightObj lightObj;
	Geo::Vector3 worldPos;
};

static enum { LIGHT_POS, LIGHT_COLOR } LightProperties;

static int light_new(lua_State* L) {
	Geo::Vector3* pos = (Geo::Vector3*)luaL_checkudata(L, 1, "Vector3");
	GXColor* color = (GXColor*)luaL_checkudata(L, 2, "Color");
	Light* ud = (Light*)lua_newuserdatauv(L, sizeof(Light), 1);
	ud->worldPos = *pos;
	GXInitLightColor((GXLightObj*)ud, *color);
	luaL_setmetatable(L, "Light");

	return 1;
}

static int light_index(lua_State* L) {
	Light* ud = (Light*)luaL_checkudata(L, 1, "Light");
	const int property = getProperty(L, &LightProperties, 2);

	switch (property) {
	case LIGHT_POS:
		vec3_new(L, &ud->worldPos);
		break;
	case LIGHT_COLOR:
		GXColor color;
		GXGetLightColor((GXLightObj*)ud, &color);
		color_new(L, color);
		break;
	}

	return 1;
}

static int light_newindex(lua_State* L) {
	Light* ud = (Light*)luaL_checkudata(L, 1, "Light");
	const int property = getProperty(L, &LightProperties, 2);

	switch (property) {
	case LIGHT_POS:
		const Geo::Vector3* pos = (Geo::Vector3*)luaL_checkudata(L, 3, "Vector3");
		ud->worldPos = *pos;
		break;
	case LIGHT_COLOR:
		const GXColor* color = (GXColor*)luaL_checkudata(L, 3, "Color");
		GXInitLightColor((GXLightObj*)ud, *color);
		break;
	}

	return 0;
}

static int lighting_setAmbient(lua_State* L) {
	GXColor* color = (GXColor*)luaL_checkudata(L, 1, "Color");
	GXSetChanAmbColor(GX_COLOR0A0, *color);

	return 0;
}

int lighting_update(lua_State* L) {
	lua_getfield(L, LUA_REGISTRYINDEX, TOGGLE_REGNAME);
	if (lua_toboolean(L, -1) == FALSE) {
		GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
		return 0;
	}
	lua_pop(L, 1);

	u32 lightMask = GX_LIGHT_NULL;
	lua_getfield(L, LUA_REGISTRYINDEX, LIGHTTABLE_REGNAME);
	for (size_t i = 0; i < MAX_LIGHTS; i++) {
		lua_rawgeti(L, -1, i + 1);
		Light* light = (Light*)luaL_testudata(L, -1, "Light");
		if (light != NULL) {
			lightMask |= maskMap[i];
			const Geo::Vector3 viewPos =
			    light->worldPos * Render3D::getCameraState().v3D; // Lights must be in view space
			GXInitLightPos((GXLightObj*)light, viewPos.x, viewPos.y, viewPos.z);
			GXLoadLightObjImm((GXLightObj*)light, maskMap[i]);
		}
		lua_pop(L, 1);
	}
	GXSetChanCtrl(GX_COLOR0A0, GX_ENABLE, GX_SRC_REG, GX_SRC_REG, lightMask, GX_DF_CLAMP, GX_AF_NONE);

	return 0;
}

int lighting_reset(lua_State* L) {
	lua_getfield(L, LUA_REGISTRYINDEX, LIGHTTABLE_REGNAME);
	for (size_t i = 0; i < MAX_LIGHTS; i++) {
		lua_pushnil(L);
		lua_rawseti(L, -2, i + 1);
	}

	return 0;
}

static int lightTable_newindex(lua_State* L) {
	lua_Integer index = luaL_checkinteger(L, 2);
	if (index < 1 || index > MAX_LIGHTS)
		luaL_argerror(L, 2, "Light index must be 1 <= index <= MAX_LIGHTS");
	GXLightObj* lightObj = (GXLightObj*)luaL_checkudata(L, 3, "Light");
	lua_rawseti(L, 1, index);

	return 0;
}

static int lighting_getLightTable(lua_State* L) {
	lua_getfield(L, LUA_REGISTRYINDEX, LIGHTTABLE_REGNAME);

	return 1;
}

static int lighting_enable(lua_State* L) {
	lua_pushboolean(L, TRUE);
	lua_setfield(L, LUA_REGISTRYINDEX, TOGGLE_REGNAME);

	return 0;
}

static int lighting_disable(lua_State* L) {
	lua_pushboolean(L, FALSE);
	lua_setfield(L, LUA_REGISTRYINDEX, TOGGLE_REGNAME);

	return 0;
}

static const luaL_Reg lighting_f[] = {
    {"Light", light_new},        {"setAmbient", lighting_setAmbient}, {"getLightTable", lighting_getLightTable},
    {"enable", lighting_enable}, {"disable", lighting_disable},       {NULL, NULL}};

int luaopen_lighting(lua_State* L) {
	GXSetChanAmbColor(GX_COLOR0A0, Render::Colors::white);
	GXSetChanMatColor(GX_COLOR0A0, Render::Colors::white);

	static const PropertyMap properties[] = {{"Position", LIGHT_POS}, {"Color", LIGHT_COLOR}, {NULL, NULL}};
	registerProperties(L, &LightProperties, properties);

	luaL_newmetatable(L, "LightTable");
	lua_pushcfunction(L, lightTable_newindex);
	lua_setfield(L, -2, "__newindex");

	lua_pushboolean(L, TRUE);
	lua_setfield(L, LUA_REGISTRYINDEX, TOGGLE_REGNAME);

	lua_newtable(L);
	luaL_setmetatable(L, "LightTable");
	lua_setfield(L, LUA_REGISTRYINDEX, LIGHTTABLE_REGNAME);
	lua_pushcfunction(L, lighting_reset);
	lua_call(L, 0, 0);

	luaL_newmetatable(L, "Light");
	lua_pushcfunction(L, light_index);
	lua_setfield(L, -2, "__index");
	lua_pushcfunction(L, light_newindex);
	lua_setfield(L, -2, "__newindex");

	luaL_newlib(L, lighting_f);
	lua_pushinteger(L, MAX_LIGHTS);
	lua_setfield(L, -2, "MAX_LIGHTS");

	return 1;
}

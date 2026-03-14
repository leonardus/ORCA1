#include <cstring>
#include <new>
#include "geometry.h"
#include "bindings.h"

static enum {
	VEC2_X,
	VEC2_Y,
} Vec2Properties;

static int vec2_index(lua_State* L) {
	Geo::Vector2* vec = (Geo::Vector2*)luaL_checkudata(L, 1, "Vector2");
	lua_Integer property = getProperty(L, &Vec2Properties, 2);

	switch (property) {
	case VEC2_X:
		lua_pushnumber(L, vec->x);
		break;
	case VEC2_Y:
		lua_pushnumber(L, vec->y);
		break;
		// TODO: vector.length
	default:
		luaL_argerror(L, 2, "no such property");
	}

	return 1;
}

static int vec2_tostring(lua_State* L) {
	luaL_checkudata(L, 1, "Vector2");
	Geo::Vector2* vec = (Geo::Vector2*)lua_touserdata(L, 1);
	lua_pushfstring(L, "(%f, %f)", vec->x, vec->y);

	return 1;
}

static int vec2_add(lua_State* L) {
	Geo::Vector2* vec_1 = (Geo::Vector2*)luaL_checkudata(L, 1, "Vector2");
	Geo::Vector2* vec_2 = (Geo::Vector2*)luaL_checkudata(L, 2, "Vector2");
	Geo::Vector2* result = (Geo::Vector2*)lua_newuserdatauv(L, sizeof(Geo::Vector2), 1);
	luaL_setmetatable(L, "Vector2");
	Geo::Vector2 sum = *vec_1 + *vec_2;
	std::memcpy(result, &sum, sizeof(Geo::Vector2));

	return 1;
}

static int vec2_sub(lua_State* L) {
	Geo::Vector2* vec_1 = (Geo::Vector2*)luaL_checkudata(L, 1, "Vector2");
	Geo::Vector2* vec_2 = (Geo::Vector2*)luaL_checkudata(L, 2, "Vector2");
	Geo::Vector2* result = (Geo::Vector2*)lua_newuserdatauv(L, sizeof(Geo::Vector2), 1);
	luaL_setmetatable(L, "Vector2");
	Geo::Vector2 difference = *vec_1 - *vec_2;
	std::memcpy(result, &difference, sizeof(Geo::Vector2));

	return 1;
}

static int vec2_mul_scalar(lua_State* L) {
	Geo::Vector2* vec = (Geo::Vector2*)luaL_checkudata(L, 1, "Vector2");
	luaL_argexpected(L, lua_isnumber(L, 2), 2, "number");
	const lua_Number scalar = lua_tonumber(L, 2);
	Geo::Vector2* result = (Geo::Vector2*)lua_newuserdatauv(L, sizeof(Geo::Vector2), 1);
	luaL_setmetatable(L, "Vector2");
	Geo::Vector2 product = *vec * scalar;
	std::memcpy(result, &product, sizeof(Geo::Vector2));

	return 1;
}

static int vec2_div_scalar(lua_State* L) {
	Geo::Vector2* vec = (Geo::Vector2*)luaL_checkudata(L, 1, "Vector2");
	luaL_argexpected(L, lua_isnumber(L, 2), 2, "number");
	const lua_Number scalar = lua_tonumber(L, 2);
	Geo::Vector2* result = (Geo::Vector2*)lua_newuserdatauv(L, sizeof(Geo::Vector2), 1);
	luaL_setmetatable(L, "Vector2");
	Geo::Vector2 quotient = *vec / scalar;
	std::memcpy(result, &quotient, sizeof(Geo::Vector2));

	return 1;
}

static int vec2_new(lua_State* L) {
	f32 x, y;
	if (lua_gettop(L) > 0) {
		luaL_argexpected(L, lua_isnumber(L, 1), 1, "number");
		luaL_argexpected(L, lua_isnumber(L, 2), 2, "number");
		x = lua_tonumber(L, 1);
		y = lua_tonumber(L, 2);
	} else {
		x = 0.0F;
		y = 0.0F;
	}

	Geo::Vector2* vec = (Geo::Vector2*)lua_newuserdatauv(L, sizeof(Geo::Vector2), 1);
	luaL_setmetatable(L, "Vector2");
	new (vec) Geo::Vector2(x, y);

	return 1;
}

void vec2_new(lua_State* L, Geo::Vector2* v) {
	Geo::Vector2* vec = (Geo::Vector2*)lua_newuserdatauv(L, sizeof(Geo::Vector2), 1);
	luaL_setmetatable(L, "Vector2");
	std::memcpy(vec, v, sizeof(Geo::Vector2));
}

int luaopen_vec2(lua_State* L) {
	static const PropertyMap properties[] = {{"X", VEC2_X}, {"Y", VEC2_Y}, {NULL, NULL}};
	registerProperties(L, &Vec2Properties, properties);

	luaL_newmetatable(L, "Vector2");
	lua_pushcfunction(L, vec2_add);
	lua_setfield(L, -2, "__add");
	lua_pushcfunction(L, vec2_div_scalar);
	lua_setfield(L, -2, "__div");
	lua_pushcfunction(L, vec2_index);
	lua_setfield(L, -2, "__index");
	lua_pushcfunction(L, vec2_mul_scalar);
	lua_setfield(L, -2, "__mul");
	lua_pushcfunction(L, vec2_sub);
	lua_setfield(L, -2, "__sub");
	lua_pushcfunction(L, vec2_tostring);
	lua_setfield(L, -2, "__tostring");
	lua_pushcfunction(L, vec2_new);

	return 1;
}

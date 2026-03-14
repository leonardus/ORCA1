#include <cstring>
#include <new>
#include "geometry.h"
#include "bindings.h"

static enum {
	VEC3_X,
	VEC3_Y,
	VEC3_Z,
} Vec3Properties;

static int vec3_index(lua_State* L) {
	Geo::Vector3* vec = (Geo::Vector3*)luaL_checkudata(L, 1, "Vector3");
	lua_Integer property = getProperty(L, &Vec3Properties, 2);

	switch (property) {
	case VEC3_X:
		lua_pushnumber(L, vec->x);
		break;
	case VEC3_Y:
		lua_pushnumber(L, vec->y);
		break;
	case VEC3_Z:
		lua_pushnumber(L, vec->z);
		break;
		// TODO: vector.length
	default:
		luaL_argerror(L, 2, "no such property");
	}

	return 1;
}

static int vec3_tostring(lua_State* L) {
	luaL_checkudata(L, 1, "Vector3");
	Geo::Vector3* vec3 = (Geo::Vector3*)lua_touserdata(L, 1);
	lua_pushfstring(L, "(%f, %f, %f)", vec3->x, vec3->y, vec3->z);

	return 1;
}

static int vec3_add(lua_State* L) {
	Geo::Vector3* vec3_1 = (Geo::Vector3*)luaL_checkudata(L, 1, "Vector3");
	Geo::Vector3* vec3_2 = (Geo::Vector3*)luaL_checkudata(L, 2, "Vector3");
	Geo::Vector3* result = (Geo::Vector3*)lua_newuserdatauv(L, sizeof(Geo::Vector3), 1);
	luaL_setmetatable(L, "Vector3");
	Geo::Vector3 sum = *vec3_1 + *vec3_2;
	std::memcpy(result, &sum, sizeof(Geo::Vector3));

	return 1;
}

static int vec3_sub(lua_State* L) {
	Geo::Vector3* vec3_1 = (Geo::Vector3*)luaL_checkudata(L, 1, "Vector3");
	Geo::Vector3* vec3_2 = (Geo::Vector3*)luaL_checkudata(L, 2, "Vector3");
	Geo::Vector3* result = (Geo::Vector3*)lua_newuserdatauv(L, sizeof(Geo::Vector3), 1);
	luaL_setmetatable(L, "Vector3");
	Geo::Vector3 difference = *vec3_1 - *vec3_2;
	std::memcpy(result, &difference, sizeof(Geo::Vector3));

	return 1;
}

static int vec3_mul_scalar(lua_State* L) {
	luaL_argexpected(L, lua_isnumber(L, 2), 2, "number");
	Geo::Vector3* vec3 = (Geo::Vector3*)luaL_checkudata(L, 1, "Vector3");
	lua_Number scalar = lua_tonumber(L, 2);
	Geo::Vector3* result = (Geo::Vector3*)lua_newuserdatauv(L, sizeof(Geo::Vector3), 1);
	luaL_setmetatable(L, "Vector3");
	Geo::Vector3 product = *vec3 * scalar;
	std::memcpy(result, &product, sizeof(Geo::Vector3));

	return 1;
}

static int vec3_div_scalar(lua_State* L) {
	luaL_argexpected(L, lua_isnumber(L, 2), 2, "number");
	Geo::Vector3* vec3 = (Geo::Vector3*)luaL_checkudata(L, 1, "Vector3");
	lua_Number scalar = lua_tonumber(L, 2);
	Geo::Vector3* result = (Geo::Vector3*)lua_newuserdatauv(L, sizeof(Geo::Vector3), 1);
	luaL_setmetatable(L, "Vector3");
	Geo::Vector3 quotient = *vec3 / scalar;
	std::memcpy(result, &quotient, sizeof(Geo::Vector3));

	return 1;
}

static int vec3_new(lua_State* L) {
	f32 x, y, z;
	if (lua_gettop(L) > 0) {
		luaL_argexpected(L, lua_isnumber(L, 1), 1, "number");
		luaL_argexpected(L, lua_isnumber(L, 2), 2, "number");
		luaL_argexpected(L, lua_isnumber(L, 3), 3, "number");
		x = lua_tonumber(L, 1);
		y = lua_tonumber(L, 2);
		z = lua_tonumber(L, 3);
	} else {
		x = 0.0F;
		y = 0.0F;
		z = 0.0F;
	}

	Geo::Vector3* vec3 = (Geo::Vector3*)lua_newuserdatauv(L, sizeof(Geo::Vector3), 1);
	luaL_setmetatable(L, "Vector3");
	new (vec3) Geo::Vector3(x, y, z);

	return 1;
}

void vec3_new(lua_State* L, Geo::Vector3* v) {
	Geo::Vector3* vec3 = (Geo::Vector3*)lua_newuserdatauv(L, sizeof(Geo::Vector3), 1);
	luaL_setmetatable(L, "Vector3");
	std::memcpy(vec3, v, sizeof(Geo::Vector3));
}

int luaopen_vec3(lua_State* L) {
	static const PropertyMap properties[] = {{"X", VEC3_X}, {"Y", VEC3_Y}, {"Z", VEC3_Z}, {NULL, NULL}};
	registerProperties(L, &Vec3Properties, properties);

	luaL_newmetatable(L, "Vector3");
	lua_pushcfunction(L, vec3_add);
	lua_setfield(L, -2, "__add");
	lua_pushcfunction(L, vec3_div_scalar);
	lua_setfield(L, -2, "__div");
	lua_pushcfunction(L, vec3_index);
	lua_setfield(L, -2, "__index");
	lua_pushcfunction(L, vec3_mul_scalar);
	lua_setfield(L, -2, "__mul");
	lua_pushcfunction(L, vec3_sub);
	lua_setfield(L, -2, "__sub");
	lua_pushcfunction(L, vec3_tostring);
	lua_setfield(L, -2, "__tostring");
	lua_pushcfunction(L, vec3_new);

	return 1;
}

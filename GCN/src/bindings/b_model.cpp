#include <cstring>
#include <new>
#include "bindings.h"
#include "model.h"

static enum {
	MDL_POS,
	MDL_ROT,
	MDL_SCALE,
	MDL_MESH,
	MDL_TEXTURE,
	MDL_ANIMPLAYER
} ModelProperties;

static int model_index(lua_State* L) {
	ModelUD* ud = (ModelUD*)luaL_checkudata(L, 1, "Model");
	lua_Integer property = getProperty(L, &ModelProperties, 2);

	switch (property) {
	case MDL_POS:
		Geo::Vector3* pos =
		    (Geo::Vector3*)lua_newuserdatauv(L, sizeof(Geo::Vector3), 1);
		luaL_setmetatable(L, "Vector3");
		std::memcpy(pos, &(ud->model.getPosition()), sizeof(Geo::Vector3));
		break;
	case MDL_SCALE:
		Geo::Vector3* scale =
		    (Geo::Vector3*)lua_newuserdatauv(L, sizeof(Geo::Vector3), 1);
		luaL_setmetatable(L, "Vector3");
		std::memcpy(scale, &(ud->model.getScale()), sizeof(Geo::Vector3));
		break;
	case MDL_MESH:
		lua_geti(L, LUA_REGISTRYINDEX, ud->ref_mesh);
		break;
	case MDL_TEXTURE:
		lua_geti(L, LUA_REGISTRYINDEX, ud->ref_texture);
		break;
	case MDL_ANIMPLAYER:
		lua_geti(L, LUA_REGISTRYINDEX, ud->ref_animplayer);
		break;
	default:
		luaL_argerror(L, 2, "no such property");
	}

	return 1;
}

static int model_newindex(lua_State* L) {
	ModelUD* ud = (ModelUD*)luaL_checkudata(L, 1, "Model");
	lua_Integer property = getProperty(L, &ModelProperties, 2);

	switch (property) {
	case MDL_POS:
		luaL_checkudata(L, 3, "Vector3");
		Geo::Vector3* pos = (Geo::Vector3*)lua_touserdata(L, 3);
		ud->model.setPosition(*pos);
		break;
	case MDL_ROT:
		luaL_checkudata(L, 3, "Vector3");
		Geo::Vector3* eulerRot = (Geo::Vector3*)lua_touserdata(L, 3);
		Geo::Quaternion rotation(*eulerRot);
		ud->model.setRotation(rotation);
		break;
	case MDL_SCALE:
		luaL_checkudata(L, 3, "Vector3");
		Geo::Vector3* scale = (Geo::Vector3*)lua_touserdata(L, 3);
		ud->model.setScale(*scale);
		break;
	case MDL_MESH:
		luaL_checkudata(L, 3, "Mesh");
		Geo::Mesh* mesh = (Geo::Mesh*)lua_touserdata(L, 3);
		ud->model.mesh = mesh;
		luaL_unref(L, LUA_REGISTRYINDEX, ud->ref_mesh);
		ud->ref_mesh = luaL_ref(L, LUA_REGISTRYINDEX);
		break;
	case MDL_TEXTURE:
		luaL_checkudata(L, 3, "Texture");
		Texture* texture = (Texture*)lua_touserdata(L, 3);
		ud->model.texture = texture;
		luaL_unref(L, LUA_REGISTRYINDEX, ud->ref_texture);
		ud->ref_texture = luaL_ref(L, LUA_REGISTRYINDEX);
		break;
	case MDL_ANIMPLAYER:
		luaL_unref(L, LUA_REGISTRYINDEX, ud->ref_animplayer);
		if (lua_isnil(L, 3)) {
			ud->ref_animplayer = LUA_NOREF;
			ud->model.animationPlayer = NULL;
			return 0;
		}
		luaL_checkudata(L, 3, "AnimationPlayer");
		AnimPlayerUD* player_ud = (AnimPlayerUD*)lua_touserdata(L, 3);
		ud->model.animationPlayer = &(player_ud->player);
		ud->ref_animplayer = luaL_ref(L, LUA_REGISTRYINDEX);
		break;
	default:
		luaL_argerror(L, 2, "no such property");
	}

	return 0;
}

static int model_gc(lua_State* L) {
	luaL_checkudata(L, 1, "Model");
	ModelUD* ud = (ModelUD*)lua_touserdata(L, 1);
	luaL_unref(L, LUA_REGISTRYINDEX, ud->ref_mesh);
	luaL_unref(L, LUA_REGISTRYINDEX, ud->ref_texture);
	luaL_unref(L, LUA_REGISTRYINDEX, ud->ref_animplayer);

	return 0;
}

static int model_new(lua_State* L) {
	luaL_checkudata(L, 1, "Mesh");
	luaL_checkudata(L, 2, "Texture");
	Geo::Mesh* mesh = (Geo::Mesh*)lua_touserdata(L, 1);
	Texture* texture = (Texture*)lua_touserdata(L, 2);

	ModelUD* ud = (ModelUD*)lua_newuserdatauv(L, sizeof(ModelUD), 1);
	lua_pushvalue(L, 1);
	ud->ref_mesh = luaL_ref(L, LUA_REGISTRYINDEX);
	lua_pushvalue(L, 2);
	ud->ref_texture = luaL_ref(L, LUA_REGISTRYINDEX);
	Model* model = new (&(ud->model)) Model;
	model->mesh = mesh;
	model->texture = texture;
	luaL_setmetatable(L, "Model");

	return 1;
}

int luaopen_model(lua_State* L) {
	static const PropertyMap properties[] = {
	    {"Position", MDL_POS},
	    {"Rotation", MDL_ROT},
	    {"Scale", MDL_SCALE},
	    {"Mesh", MDL_MESH},
	    {"Texture", MDL_TEXTURE},
	    {"AnimationPlayer", MDL_ANIMPLAYER},
	    {NULL, NULL}};
	registerProperties(L, &ModelProperties, properties);

	luaL_newmetatable(L, "Model");
	lua_pushcfunction(L, model_index);
	lua_setfield(L, -2, "__index");
	lua_pushcfunction(L, model_newindex);
	lua_setfield(L, -2, "__newindex");
	lua_pushcfunction(L, model_gc);
	lua_setfield(L, -2, "__gc");
	lua_pushcfunction(L, model_new);

	return 1;
}

#include <new>
#include "bindings.h"
#include "anim.h"
#include "scripting.h"

static void animation_onCreateInstance(void* instance, void* fileBuffer, std::size_t nb) {
	new (instance) Animation(fileBuffer);
}

static int animation_onCreateUserdata(lua_State* L) {
	luaL_setmetatable(L, "Animation");

	return 1;
}

int luaopen_animation(lua_State* L) {
	luaL_newmetatable(L, "Animation");
	const AssetDescriptor animationDescriptor = {
	    "Anim",
	    AssetDescriptor::DESTINATION_MRAM,
	    sizeof(Animation),
	    animation_onCreateInstance,
	    animation_onCreateUserdata,
	};
	registerAssetDescriptor(L, animationDescriptor);

	return 0;
}

static int animationplayer_gc(lua_State* L) {
	luaL_checkudata(L, 1, "AnimationPlayer");
	AnimPlayerUD* ud = (AnimPlayerUD*)lua_touserdata(L, 1);
	luaL_unref(L, LUA_REGISTRYINDEX, ud->ref_anim);
	luaL_unref(L, LUA_REGISTRYINDEX, ud->ref_mesh);

	return 0;
}

static int animationplayer_step(lua_State* L) {
	luaL_checkudata(L, 1, "AnimationPlayer");
	luaL_argexpected(L, lua_isnumber(L, 2), 2, "number");
	lua_Number steptime = lua_tonumber(L, 2);
	if (steptime < 0.0F)
		luaL_error(L, "AnimationPlayer step time must be >= 0.0");

	AnimPlayerUD* ud = (AnimPlayerUD*)lua_touserdata(L, 1);
	ud->player.step(steptime);
	ud->player.process();

	return 0;
}

static int animationplayer_new(lua_State* L) {
	luaL_checkudata(L, 1, "Animation");
	luaL_checkudata(L, 2, "Mesh");
	Animation* anim = (Animation*)lua_touserdata(L, 1);
	Geo::Mesh* mesh = (Geo::Mesh*)lua_touserdata(L, 2);

	AnimPlayerUD* ud = (AnimPlayerUD*)lua_newuserdatauv(L, sizeof(AnimPlayerUD), 1);
	lua_pushvalue(L, 1);
	ud->ref_anim = luaL_ref(L, LUA_REGISTRYINDEX);
	lua_pushvalue(L, 2);
	ud->ref_mesh = luaL_ref(L, LUA_REGISTRYINDEX);
	new (&(ud->player)) AnimationPlayer(anim, mesh);
	luaL_setmetatable(L, "AnimationPlayer");

	return 1;
}

static const luaL_Reg animationplayer_f[] = {{"new", animationplayer_new}, {NULL, NULL}};

static const luaL_Reg animationplayer_m[] = {{"step", animationplayer_step}, {NULL, NULL}};

int luaopen_animationplayer(lua_State* L) {
	luaL_newmetatable(L, "AnimationPlayer");
	lua_pushcfunction(L, animationplayer_gc);
	lua_setfield(L, -2, "__gc");
	lua_newtable(L);
	luaL_setfuncs(L, animationplayer_m, 0);
	lua_setfield(L, -2, "__index");

	luaL_newlib(L, animationplayer_f);

	return 1;
}

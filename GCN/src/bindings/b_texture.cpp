#include <new>
#include "bindings.h"
#include "texture.h"
#include "scripting.h"

static enum { TEX_WIDTH, TEX_HEIGHT } TextureProperties;

int texture_index(lua_State* L) {
	Texture* texture = (Texture*)luaL_checkudata(L, 1, "Texture");
	const lua_Integer property = getProperty(L, &TextureProperties, 2);

	switch (property) {
	case TEX_WIDTH:
		lua_pushinteger(L, texture->getWidth());
		break;
	case TEX_HEIGHT:
		lua_pushinteger(L, texture->getHeight());
		break;
	default:
		luaL_argerror(L, 2, "no such property");
	}

	return 1;
}

void texture_onCreateInstance(void* instance, void* fileData, std::size_t nb) { new (instance) Texture(fileData); }

int texture_onCreateUserdata(lua_State* L) {
	luaL_setmetatable(L, "Texture");

	return 1;
}

int luaopen_texture(lua_State* L) {
	static const PropertyMap properties[] = {{"Width", TEX_WIDTH}, {"Height", TEX_HEIGHT}, {NULL, NULL}};
	registerProperties(L, &TextureProperties, properties);

	const AssetDescriptor textureDescriptor = {"Texture", AssetDescriptor::DESTINATION_MRAM, sizeof(Texture),
	                                           texture_onCreateInstance, texture_onCreateUserdata};
	registerAssetDescriptor(L, textureDescriptor);

	luaL_newmetatable(L, "Texture");
	lua_pushcfunction(L, texture_index);
	lua_setfield(L, -2, "__index");

	return 0;
}

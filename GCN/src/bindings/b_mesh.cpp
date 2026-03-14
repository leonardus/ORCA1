#include <new>
#include "bindings.h"
#include "geometry.h"
#include "scripting.h"

void mesh_onCreateInstance(void* instance, void* fileBuffer, std::size_t nb) { new (instance) Geo::Mesh(fileBuffer); }

int mesh_onCreateUserdata(lua_State* L) {
	luaL_setmetatable(L, "Mesh");

	return 1;
}

int luaopen_mesh(lua_State* L) {
	luaL_newmetatable(L, "Mesh");
	const AssetDescriptor meshDescriptor = {"Mesh", AssetDescriptor::DESTINATION_MRAM, sizeof(Geo::Mesh),
	                                        mesh_onCreateInstance, mesh_onCreateUserdata};
	registerAssetDescriptor(L, meshDescriptor);

	return 0;
}

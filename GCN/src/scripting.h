#include <cstddef>
#include "filesystem.h"
#include "lua/lua.h"

struct AssetDescriptor {
	const char* typeName;
	enum { DESTINATION_MRAM, DESTINATION_ARAM } destination;
	std::size_t userdataSz;
	void (*onCreateInstance)(void* instance, void* fileBuffer, std::size_t nb);
	int (*onCreateUserdata)(lua_State* L);
	/*
	onCreateUserdata()
	Parameters:
	(1) Filename of the file loaded
	(2) Userdata of size userdataSz with contents of instance
	Return:
	(1) One value which will be registered accordingly in Res
	*/
};
void registerAssetDescriptor(lua_State* L, AssetDescriptor descriptor);

namespace Game {
struct Threads {
	lua_State* mainThread;
	lua_State* updateThread;
};
Threads init(const File& script);
void tick(Threads threads);
}; // namespace Game

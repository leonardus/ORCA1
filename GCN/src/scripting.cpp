#include <map>
#include <dolphin.h>
#include <cstring>
#include <string>
#include <string.h>
#include <new>
#include "lua/lua.h"
#include "lua/lauxlib.h"
#include "lua/lualib.h"
#include "anim.h"
#include "audio.h"
#include "bindings.h"
#include "geometry.h"
#include "mem.h"
#include "render.h"
#include "scripting.h"
#include "filesystem.h"

static const f32 FPS_LIMIT = 120.0F;

extern Mem::StackAllocator* g_stackMRAM;
extern Mem::StackAllocator* g_stackARAM;

static void* gcnLuaAllocator(void* ud, void* ptr, size_t osize, size_t nsize) {
	if (nsize == 0) {
		if (ptr != NULL)
			OSFree(ptr);
		return NULL;
	} else {
		void* newBlock = OSAlloc((u32)(OSRoundUp32B(nsize)));
		if (!newBlock)
			OSHalt("Lua ran out of memory.");
		if (ptr != NULL) {
			std::memcpy(newBlock, ptr, nsize > osize ? osize : nsize);
			OSFree(ptr);
		}
		return newBlock;
	}
}

static int doNothing(lua_State* L) { return 0; }

static void printErrorAndHalt(lua_State* L) {
	OSReport("%s\n", lua_tostring(L, -1)); // error object
	lua_pop(L, 1);

	luaL_traceback(L, L, NULL, 0);
	OSReport("%s\n", lua_tostring(L, -1));
	lua_pop(L, 1);

	PPCHalt();
}

static int msgh(lua_State* L) {
	printErrorAndHalt(L);
	return 0;
}

static void loadLuaFile(lua_State* L, const File& script) {
	const int bufferResult = luaL_loadbuffer(L, (const char*)script.getContents(), script.getSize(), script.getName());
	if (bufferResult != LUA_OK) {
		printErrorAndHalt(L);
	}
}

void registerAssetDescriptor(lua_State* L, AssetDescriptor descriptor) {
	lua_getfield(L, LUA_REGISTRYINDEX, "AssetDescriptors");
	lua_pushstring(L, descriptor.typeName);
	AssetDescriptor* ud = (AssetDescriptor*)lua_newuserdatauv(L, sizeof(AssetDescriptor), 1);
	std::memcpy(ud, &descriptor, sizeof(AssetDescriptor));
	lua_settable(L, -3);
	lua_pop(L, 1);
}

static struct AssetQueueItem {
	DVDFileInfo file;
	void* fileBuffer;
	void* instance;
	AssetDescriptor* assetDescriptor;
	AssetQueueItem* next;
	int ref_key;      // (Lua reference)
	int ref_filename; // (Lua reference)
	bool registered;
};

// loading queue implemented as linked list
static AssetQueueItem* volatile assetQueue = NULL;

static bool isLevelLoading(lua_State* L) {
	lua_getfield(L, LUA_REGISTRYINDEX, "Loading");
	bool loading = lua_toboolean(L, -1);
	lua_pop(L, 1);
	return loading;
}

static void dvdReadFinished(s32 result, DVDFileInfo* fileInfo);
static void loadNextAsset(AssetQueueItem* prev) {
	AssetQueueItem* queueItem = prev == NULL ? assetQueue : prev->next;
	if (queueItem == NULL)
		return;
	DVDFileInfo* fileInfo = (DVDFileInfo*)queueItem;
	const std::size_t length = OSRoundUp32B(DVDGetLength(fileInfo));
	void* buffer = g_stackMRAM->alloc(length, STACK_SIDE_RIGHT);
	queueItem->fileBuffer = buffer;
	DVDReadAsync(fileInfo, buffer, length, 0, dvdReadFinished);
}

static void createAssetInstance(AssetQueueItem* queueItem) {
	void* instance = OSAlloc(queueItem->assetDescriptor->userdataSz);
	queueItem->assetDescriptor->onCreateInstance(instance, queueItem->fileBuffer,
	                                             DVDGetLength((DVDFileInfo*)queueItem));
	g_stackMRAM->clear(STACK_SIDE_RIGHT);
	queueItem->instance = instance;
	loadNextAsset(queueItem);
}

static struct AssetDMATransfer {
	ARQRequest request;
	AssetQueueItem* queueItem;
};

static void assetDMAFinished(u32 request) {
	AssetDMATransfer* dma = (AssetDMATransfer*)request;
	createAssetInstance(dma->queueItem);
	OSFree(dma);
}

static void dvdReadFinished(s32 result, DVDFileInfo* fileInfo) {
	AssetQueueItem* queueItem = (AssetQueueItem*)fileInfo;
	if (queueItem->assetDescriptor->destination == AssetDescriptor::DESTINATION_ARAM) {
		AssetDMATransfer* dma = (AssetDMATransfer*)OSAlloc(sizeof(AssetDMATransfer));
		dma->queueItem = queueItem;
		const std::size_t length = OSRoundUp32B(DVDGetLength(fileInfo));
		void* bufARAM = g_stackARAM->alloc(length, STACK_SIDE_LEFT);
		void* bufMRAM = queueItem->fileBuffer;
		queueItem->fileBuffer = bufARAM;
		ARQPostRequest((ARQRequest*)dma, 0, ARQ_TYPE_MRAM_TO_ARAM, ARQ_PRIORITY_HIGH, (u32)bufMRAM, (u32)bufARAM,
		               length, assetDMAFinished);
		return;
	} else {
		createAssetInstance(queueItem);
	}
}

static int registerAssets(lua_State* L) {
	lua_settop(L, 0);
	lua_getglobal(L, "Res");
	if (lua_isnil(L, -1)) {
		lua_pop(L, 1);
		lua_newtable(L);
		lua_pushvalue(L, -1);
		lua_setglobal(L, "Res");
	}

	AssetQueueItem* queueItem = assetQueue;
	while (queueItem != NULL) {
		if ((queueItem->instance != NULL) && (queueItem->registered == FALSE)) {
			lua_pushcfunction(L, queueItem->assetDescriptor->onCreateUserdata);
			lua_rawgeti(L, LUA_REGISTRYINDEX, queueItem->ref_filename);
			void* ud = lua_newuserdatauv(L, queueItem->assetDescriptor->userdataSz, 1);
			std::memcpy(ud, queueItem->instance, queueItem->assetDescriptor->userdataSz);
			lua_call(L, 2, 1);

			lua_getfield(L, 1, queueItem->assetDescriptor->typeName);
			if (lua_isnil(L, -1)) {
				lua_pop(L, 1);
				lua_newtable(L);
				lua_pushvalue(L, -1);
				lua_setfield(L, 1, queueItem->assetDescriptor->typeName);
			}

			lua_rawgeti(L, LUA_REGISTRYINDEX, queueItem->ref_key);
			lua_pushvalue(L, -3);
			lua_settable(L, -3);
			lua_pop(L, 1);

			luaL_unref(L, LUA_REGISTRYINDEX, queueItem->ref_key);
			luaL_unref(L, LUA_REGISTRYINDEX, queueItem->ref_filename);
			queueItem->ref_key = LUA_NOREF;
			queueItem->ref_filename = LUA_NOREF;
			queueItem->registered = TRUE;
		}
		queueItem = queueItem->next;
	}

	return 0;
}

static int loadLevel(lua_State* L) {
	if (isLevelLoading(L))
		luaL_error(L, "attempted to load a level while level is already loading");
	lua_pushboolean(L, TRUE);
	lua_setfield(L, LUA_REGISTRYINDEX, "isLoading");

	lua_newtable(L);
	lua_setglobal(L, "Res");
	lua_newtable(L);
	lua_setglobal(L, "Stage3D");
	lua_newtable(L);
	lua_setglobal(L, "Stage2D");

	assetQueue = NULL;
	g_stackMRAM->clear(STACK_SIDE_BOTH);
	Audio::reset();
	lua_pushcfunction(L, camera_reset);
	lua_call(L, 0, 0);
	lua_pushcfunction(L, lighting_reset);
	lua_call(L, 0, 0);

	luaL_argexpected(L, lua_istable(L, 1), 1, "table");
	lua_settop(L, 1);
	lua_pushvalue(L, -1);
	lua_setfield(L, LUA_REGISTRYINDEX, "level");

	lua_pushboolean(L, TRUE);
	lua_setfield(L, LUA_REGISTRYINDEX, "Loading");

	lua_getfield(L, 1, "assets");
	if (!lua_istable(L, -1)) {
		lua_pop(L, 1);
		lua_newtable(L);
		lua_pushvalue(L, -1);
		lua_setfield(L, 1, "assets");
	}
	lua_remove(L, 1); // now, 1 = assets

	AssetQueueItem* assetQueue_last = NULL;

	lua_pushnil(L);
	while (lua_next(L, 1) != 0) { // level.assets
		lua_getfield(L, LUA_REGISTRYINDEX, "AssetDescriptors");
		lua_pushvalue(L, -3); // asset type name
		lua_gettable(L, -2);
		if (lua_isnil(L, -1)) {
			OSReport("WARNING: Unknown asset type '%s', skipping.\n", luaL_tolstring(L, -4, NULL));
			lua_pop(L, 4);
			continue;
		}
		AssetDescriptor* assetDescriptor = (AssetDescriptor*)lua_touserdata(L, -1);
		lua_pop(L, 2);

		lua_pushnil(L);
		while (lua_next(L, -2) != 0) { // all assets of given type
			AssetQueueItem* queueItem = (AssetQueueItem*)OSAlloc(sizeof(AssetQueueItem));
			if (assetQueue == NULL) {
				assetQueue = queueItem;
				assetQueue_last = queueItem;
			}
			DVDFileInfo* file = (DVDFileInfo*)queueItem;

			const char* filename = luaL_tolstring(L, -1, NULL);
			if (!Filesystem::exists(filename))
				luaL_error(L, "Could not find file: '%s'", filename);
			DVDOpen(filename, file);

			queueItem->ref_filename = luaL_ref(L, LUA_REGISTRYINDEX);
			queueItem->fileBuffer = NULL;
			queueItem->instance = NULL;
			lua_pushvalue(L, -2);
			queueItem->ref_key = luaL_ref(L, LUA_REGISTRYINDEX);
			queueItem->registered = FALSE;
			assetQueue_last->next = queueItem;
			queueItem->next = NULL;
			queueItem->assetDescriptor = assetDescriptor;
			assetQueue_last = queueItem;

			lua_pop(L, 1);
		}
		lua_pop(L, 1);
	}
	lua_pop(L, 1);

	loadNextAsset(NULL);

	return 0;
}

Game::Threads Game::init(const File& script) {
	Game::Threads threads;

	static void* ud;
	lua_State* L = lua_newstate(gcnLuaAllocator, ud);
	threads.mainThread = L;
	lua_newthread(L);
	threads.updateThread = lua_tothread(L, -1);
	/* Setting this registry field is necessary because otherwise the thread will get GC'd by Lua. */
	lua_setfield(L, LUA_REGISTRYINDEX, "UpdateThread");
	lua_atpanic(L, msgh);

	luaL_newmetatable(L, "AssetDescriptor");
	lua_pop(L, 1);
	lua_newtable(L);
	lua_setfield(L, LUA_REGISTRYINDEX, "AssetDescriptors");

	luaL_openlibs(L);
	openAllBindings(L);
	lua_pushcfunction(L, msgh);

	lua_pushcfunction(L, loadLevel);
	loadLuaFile(L, script);
	lua_pcall(L, 0, 1, 1);
	lua_pcall(L, 1, 0, 1);

	lua_pop(L, 1);
	return threads;
}

void Game::tick(Game::Threads threads) {
	lua_State* L = threads.mainThread;

	if (lua_gettop(L) > 0) {
		OSReport("Warning! Lua stack is imbalanced. Height=%d\n", lua_gettop(L));
		lua_settop(L, 0);
	}

	static OSTick lastTick;
	OSTick currentTick;
	f32 deltaTime = 0;
	while (deltaTime < 1.0F / FPS_LIMIT) {
		currentTick = OSGetTick();
		deltaTime = (f32)(OSTicksToMicroseconds(OSDiffTick(currentTick, lastTick))) / 1000000.0F;
	}
	lastTick = currentTick;

	lua_pushcfunction(L, msgh);
	const int si_msgh = lua_gettop(L);

	lua_pushcfunction(L, input_update);
	lua_pcall(L, 0, 0, si_msgh);

	lua_getfield(L, LUA_REGISTRYINDEX, "level");
	if (!lua_istable(L, -1))
		luaL_error(L, "level is missing from registry (nil) or not a table");

	lua_pushcfunction(L, registerAssets);
	lua_pcall(L, 0, 0, si_msgh);

	const bool _isLoading = isLevelLoading(L);

	if (_isLoading) {
		bool doneLoading = TRUE;
		AssetQueueItem* queueItem = assetQueue;
		while (queueItem != NULL) {
			if (queueItem->registered == FALSE) {
				doneLoading = FALSE;
				break;
			}
			queueItem = queueItem->next;
		}
		if (doneLoading == TRUE) {
			queueItem = assetQueue;
			while (queueItem != NULL) {
				AssetQueueItem* next = queueItem->next;
				DVDClose((DVDFileInfo*)queueItem);
				OSFree((void*)queueItem);
				queueItem = next;
			}
			assetQueue = NULL;
			lua_getfield(L, -1, "init");
			if (!lua_isfunction(L, -1)) {
				lua_pop(L, 1);
				lua_pushcfunction(L, doNothing);
			}
			lua_pcall(L, 0, 0, si_msgh);
			lua_pushboolean(L, FALSE);
			lua_setfield(L, LUA_REGISTRYINDEX, "Loading");
		}
	}

	lua_getfield(L, -1, _isLoading ? "load" : "update");
	if (!lua_isfunction(L, -1)) {
		lua_pop(L, 1);
		lua_pushcfunction(L, doNothing);
	}
	int ref_nextLevel = LUA_NOREF;
	if (_isLoading) {
		lua_pcall(L, 0, 0, si_msgh);
	} else {
		lua_State* update = threads.updateThread;
		lua_xmove(L, update, 1);
		lua_pushnumber(update, (lua_Number)deltaTime);
		int nresults = 0;
		const int statusCode = lua_resume(update, L, 1, &nresults);

		switch (statusCode) {
		case LUA_ERRRUN:
			printErrorAndHalt(update);
			break;
		case LUA_YIELD:
			if (nresults != 1 || !lua_istable(update, -1))
				luaL_error(L, "coroutine.yield(): expected one table");
			lua_pushvalue(update, -1);
			lua_xmove(update, L, 1);
			ref_nextLevel = luaL_ref(L, LUA_REGISTRYINDEX);
			lua_resetthread(update);
			break;
		case LUA_OK:
			lua_pop(update, nresults);
			break;
		default:
			OSReport("Coroutine returned status code %d.\n", statusCode);
			PPCHalt();
		}
	}

	if (ref_nextLevel != LUA_NOREF) {
		lua_pushcfunction(L, loadLevel);
		lua_rawgeti(L, LUA_REGISTRYINDEX, ref_nextLevel);
		luaL_unref(L, LUA_REGISTRYINDEX, ref_nextLevel);
		lua_pcall(L, 1, 0, si_msgh);
	} else {
		Render::beginFrame();

		Render3D::beginFrame();
		lua_pushcfunction(L, lighting_update);
		lua_call(L, 0, 0);

		lua_getglobal(L, "Stage3D");
		if (!lua_istable(L, -1)) {
			luaL_error(L, "(Stage3D) table expected, got %s", lua_typename(L, lua_type(L, -1)));
		}
		lua_pushnil(L);
		while (lua_next(L, -2) != 0) {
			ModelUD* model = (ModelUD*)luaL_testudata(L, -1, "Model");
			if (model != NULL)
				Render3D::draw(model->model);
			lua_pop(L, 1);
		}
		lua_pop(L, 1);

		Render2D::beginFrame();
		lua_getglobal(L, "Stage2D");
		if (!lua_istable(L, -1)) {
			luaL_error(L, "(Stage2D) table expected, got %s", lua_typename(L, lua_type(L, -1)));
		}
		lua_pushnil(L);
		while (lua_next(L, -2) != 0) {
			UIElem* elem = (UIElem*)luaL_testudata(L, -1, "UIElem");
			if (elem != NULL)
				Render2D::draw(*elem);
			lua_pop(L, 1);
		}
		lua_pop(L, 1);

		Render::endFrame();
	}

	lua_pop(L, 2); // level, msgh
}

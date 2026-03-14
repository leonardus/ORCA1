#include <new>
#include <dolphin.h>
#pragma once on
#include "geometry.h"
#include "filesystem.h"
#include "texture.h"
#include "input.h"
#include "lua/lua.h"
#include "mem.h"
#include "render.h"
#include "scripting.h"
#include "audio.h"

const size_t HEAP_SIZE = 0x100000; // 1MB
Mem::StackAllocator* g_stackMRAM;

void main() {
	OSInit();
	DVDInit();
	ARInit(NULL, 0);

	void* heapEnd = (void*)OSRoundDown32B((u8*)OSGetArenaLo() + HEAP_SIZE);
	OSSetArenaLo(OSInitAlloc(OSGetArenaLo(), heapEnd, 1));
	OSHeapHandle primHeap = OSCreateHeap((void*)OSRoundUp32B(OSGetArenaLo()), heapEnd);
	OSSetCurrentHeap(primHeap);
	OSSetArenaLo(heapEnd);

	Audio::init();
	Render::init();
	Input::init();

	g_stackMRAM = (Mem::StackAllocator*)Mem::arenaAlloc(sizeof(Mem::StackAllocator));
	g_stackMRAM = new (g_stackMRAM)
	    Mem::StackAllocator((void*)OSRoundUp32B(OSGetArenaLo()),
	                        OSRoundDown32B((size_t)((u8*)OSGetArenaHi() - (u8*)OSGetArenaLo())), "stackMRAM");
	OSSetArenaLo(OSGetArenaHi());

	File script("script/main.lua");
	Game::Threads threads = Game::init(script);
	g_stackMRAM->clear(STACK_SIDE_RIGHT);

	while (1) {
		if (OSGetResetButtonState() == TRUE) {
			OSReport("Reset button pressed. Waiting for button release before "
			         "restarting...\n");
			while (OSGetResetButtonState() == TRUE) {
			}
			// TODO: There are some recommendations in the SDK documentation
			// that should be handled here before issuing the reset.
			OSReport("System restarting NOW!...\n");
			OSResetSystem(OS_RESET_RESTART, 0, FALSE);
		}
		Input::tick();
		Game::tick(threads);
	}
}

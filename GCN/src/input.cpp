#include <cstddef>
#include <vector>
#include <string.h>
#include "input.h"

PADStatus Input::status[PAD_MAX_CONTROLLERS];

void Input::init(void) {
	PADInit();
	SISetSamplingRate(1u); // 1 millisecond
	PADRead(status);
}

void Input::tick(void) {
	PADRead(status);
	PADClamp(status);

	// profiling data for hot plugging support
	/* N[OSREPORT]: Stopwatch [Reset]	:
	 * N[OSREPORT]: 	Total= 31465 us
	 * N[OSREPORT]: 	Hits = 14629
	 * N[OSREPORT]: 	Min  = 1 us
	 * N[OSREPORT]: 	Max  = 45 us
	 * N[OSREPORT]: 	Mean = 2 us
	 */
	u32 resetBits = 0;
	for (size_t i = 0; i < PAD_MAX_CONTROLLERS; i++) {
		if (status[i].err == PAD_ERR_NO_CONTROLLER)
			resetBits |= PAD_CHAN0_BIT >> i;
	}
	PADReset(resetBits);
}

bool Input::isConnected(Controller controller) { return status[controller].err == PAD_ERR_NONE; }

Geo::Vector2 Input::getStick(Controller controller) {
	return (Geo::Vector2){status[controller].stickX, status[controller].stickY};
}

Geo::Vector2 Input::getSubstick(Controller controller) {
	return (Geo::Vector2){status[controller].substickX, status[controller].substickY};
}

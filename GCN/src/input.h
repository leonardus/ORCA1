#include <dolphin.h>
#include "geometry.h"

namespace Input {
enum Controller { CONTROLLER1 = 0, CONTROLLER2, CONTROLLER3, CONTROLLER4 };
extern PADStatus status[PAD_MAX_CONTROLLERS];
void init(void);
void tick(void);
bool isConnected(Controller controller);
Geo::Vector2 getStick(Controller controller);
Geo::Vector2 getSubstick(Controller controller);
} // namespace Input

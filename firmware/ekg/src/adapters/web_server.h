#pragma once

#include "../app/controller.h"
#include "../app/network_port.h"
#include "live_stream.h"

namespace ekg {

// Runs in its own task, so requests don't hold up sampling.
bool startWebServer(Controller& controller, NetworkPort& network, LiveStream& liveStream);

}  // namespace ekg

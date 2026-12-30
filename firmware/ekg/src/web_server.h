#pragma once

namespace ekg {

// Runs in its own task, so requests don't hold up sampling.
bool startWebServer();

}  // namespace ekg

#pragma once
#include <string>

namespace chr::platform {

// stdout and stderr sent to `path`, emptied first, each line kept whoever writes it: this program's two streams, and
// anything else in the process that writes straight to their handles (a graphics driver's loader under SDL does). True
// when both streams go there; false (the output left where it went) when the file can't be made.
bool log_streams_to(const std::string& path);

}  // namespace chr::platform

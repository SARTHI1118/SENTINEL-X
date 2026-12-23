#include "agent_version.h"

int main() {
    // Foundation-only executable. Telemetry collection is intentionally not implemented.
    return sentinel::windows::kAgentVersion[0] == '\0' ? 1 : 0;
}

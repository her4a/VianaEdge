#include "../Application/Agent/AgentWorker.h"
#include <iostream>

int main() {
    std::cout << "----------------------------------------" << std::endl;
    std::cout << "             VIANA EDGE AGENT           " << std::endl;
    std::cout << "----------------------------------------" << std::endl;

    // 1. Create the worker
    AgentWorker agent;

    // 2. Setup (Load DB, Config, Identity)
    agent.Initialize();

    // 3. Run (Start the loop)
    agent.Run();

    return 0;
}
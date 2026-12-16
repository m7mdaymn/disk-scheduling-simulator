// Disk Scheduling Simulator - Operating Systems (CSE353), Project 6.
//
// Entry point: reads the command line and starts the chosen mode.
#include <iostream>

#include "disksim/app/Application.hpp"
#include "disksim/app/CommandLine.hpp"
#include "disksim/app/Commands.hpp"

int main(int argc, char* argv[]) {
    using disksim::app::CommandLine;
    try {
        CommandLine command = disksim::app::parseCommandLine(argc, argv);
        command.settings.dataDirectory = disksim::app::resolveDataDirectory(command.settings.dataDirectory, argv[0]);

        switch (command.mode) {
            case CommandLine::Mode::Help:
                std::cout << disksim::app::usage();
                return 0;
            case CommandLine::Mode::Demo:
                return disksim::app::runDemo(command.settings, std::cout, command.exportFiles);
            case CommandLine::Mode::Compare:
                return disksim::app::runCompareFile(command.settings, std::cout, command.workloadFile, command.policy,
                                                    command.exportFiles);
            case CommandLine::Mode::Evaluate:
                return disksim::app::runEvaluation(command.settings, std::cout, command.exportFiles);
            case CommandLine::Mode::Interactive:
                return disksim::app::Application(command.settings, std::cin, std::cout).run();
        }
    } catch (const std::invalid_argument& error) {
        std::cerr << "error: " << error.what() << "\n\n" << disksim::app::usage();
        return 2;
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}

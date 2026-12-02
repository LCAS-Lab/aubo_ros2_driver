#include <iostream>
#include <string>
#include <aubo_sdk/rpc.h>
#include <aubo/robot/motion_control.h>

using namespace arcs::aubo_sdk;

int main()
{
    std::string username, password;
    std::getline(std::cin, username);
    std::getline(std::cin, password);

    RpcClient rpc;

    try {
        rpc.setRequestTimeout(1000);
        rpc.connect("192.168.22.2", 30004);
        rpc.login(username, password);

        auto names = rpc.getRobotNames();

        if (names.size() != 1) {
            std::cerr << "Unexpected robot count\n";
            rpc.logout();
            return 1;
        }

        std::cout << "Robot: " << names.front() << "\n";

        auto motion = rpc.getRobotInterface(names.front())
                         ->getMotionControl();

        try {
            auto mode = motion->getServoModeSelect();
            std::cout << "[PASS] getServoModeSelect(): "
                      << mode << "\n";
        } catch (const std::exception& e) {
            std::cout << "[FAIL] getServoModeSelect(): "
                      << e.what() << "\n";
        }

        try {
            auto enabled = motion->isServoModeEnabled();
            std::cout << "[PASS] isServoModeEnabled(): "
                      << std::boolalpha << enabled << "\n";
        } catch (const std::exception& e) {
            std::cout << "[FAIL] isServoModeEnabled(): "
                      << e.what() << "\n";
        }

        rpc.logout();

    } catch (const std::exception& e) {
        std::cerr << "[ERROR] " << e.what() << "\n";
        return 1;
    }

    return 0;
}

#include <iostream>
#include "../include/config.hpp"

int main()
{
    std::cout << "========================================" << std::endl;
    std::cout << " Config Class Demo" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << std::endl;

    // Create config (loads from file or creates default)
    Config config;
    std::cout << std::endl;

    // Display current configuration
    config.print();
    std::cout << std::endl;

    // Modify settings
    std::cout << "Modifying settings..." << std::endl;
    config.dataPath = "custom_data/";
    config.enableLogging = false;
    std::cout << std::endl;

    // Save changes
    config.save();
    std::cout << std::endl;

    // Display updated configuration
    std::cout << "Updated configuration:" << std::endl;
    config.print();

    return 0;
}

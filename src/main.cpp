#include <iostream>
#include <string>
#include "../include/parser.hpp"
#include "../include/executor.hpp"
#include "../include/logger.hpp"
#include "../include/config.hpp"
using namespace std;

int main()
{
    // Load configuration
    Config config;
    cout << endl;

    cout << "======================================" << endl;
    cout << " Welcome to mini-sql-db v0.7.1 🚀" << endl;
    cout << " Now with TRANSACTION SUPPORT! 🔄" << endl;
    cout << " Type your SQL commands below." << endl;
    cout << " Type 'exit' to quit." << endl;
    cout << " Type 'SHOW CONFIG' to view settings." << endl;
    cout << " Logging enabled: " << config.logPath << "commands.log" << endl;
    cout << "======================================" << endl;
    cout << endl;

    // Display current configuration
    config.print();

    Parser parser;
    Executor executor;
    Logger logger;
    string input;

    while (true)
    {
        cout << "> ";
        getline(cin, input);

        if (input == "exit" || input == "quit")
        {
            logger.logCommand("exit");
            cout << "Goodbye!" << endl;
            break;
        }

        if (input.empty())
            continue;

        // Handle SHOW CONFIG command
        if (input == "SHOW CONFIG" || input == "show config")
        {
            logger.logCommand(input);
            config.print();
            continue;
        }

        // Log the command
        logger.logCommand(input);

        // Parse and execute the SQL command
        SQLCommand cmd = parser.parse(input);
        executor.execute(cmd);
    }

    return 0;
}

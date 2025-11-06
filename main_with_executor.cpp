#include <iostream>
#include <string>
#include "../include/parser.hpp"
#include "../include/executor.hpp"
using namespace std;

int main()
{
    cout << "======================================" << endl;
    cout << " Welcome to mini-sql-db v0.2 🚀" << endl;
    cout << " Type your SQL commands below." << endl;
    cout << " Type 'exit' to quit." << endl;
    cout << "======================================" << endl;

    Parser parser;
    Executor executor;
    string input;

    while (true)
    {
        cout << "> ";
        getline(cin, input);

        if (input == "exit" || input == "quit")
        {
            cout << "Goodbye!" << endl;
            break;
        }

        if (input.empty())
            continue;

        // Parse and execute the SQL command
        SQLCommand cmd = parser.parse(input);
        executor.execute(cmd);
    }

    return 0;
}

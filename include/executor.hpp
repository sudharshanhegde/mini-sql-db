#pragma once
#include "parser.hpp"
#include "simple_storage.hpp"
#include "logger.hpp"
#include "transaction_manager.hpp"
#include "transaction_isolation.hpp"

class Executor
{
private:
    Storage storage;
    Logger logger;
    TransactionManager txnManager;
    TransactionIsolationManager isolationManager;

public:
    void execute(const SQLCommand &cmd);
};

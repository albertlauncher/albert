// Copyright (c) 2022-2025 Manuel Schneider

#pragma once
#include "querycontext.h"
#include "queryexecution.h"
#include <memory>
namespace albert{ class GlobalQueryHandler; }

class GlobalQueryExecution final : public albert::QueryExecution
{
public:
    GlobalQueryExecution(albert::QueryContext context,
                         std::vector<albert::GlobalQueryHandler *> query_handlers);
    ~GlobalQueryExecution();

private:
    // albert::QueryExecution
    void cancel() override;
    void fetchMore() override;
    bool canFetchMore() const override;

    class Private;
    albert::QueryContext context;
    std::unique_ptr<Private> d;
};

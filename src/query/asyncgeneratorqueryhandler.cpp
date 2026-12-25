// Copyright (c) 2023-2025 Manuel Schneider

#include "asyncgeneratorqueryhandler.h"
#include "logging.h"
#include "queryexecution.h"
#include <QCoroAsyncGenerator>
#include <QCoroTask>
using namespace Qt::StringLiterals;
using namespace albert;
using namespace std;

class AsyncExecution final : public QueryExecution
{
    QueryContext context;
    AsyncItemGenerator generator;
    optional<AsyncItemGenerator::iterator> iterator;
    QCoro::Task<> fetch_task;

public:

    AsyncExecution(QueryContext ctx, AsyncItemGenerator &&gen)
        : context(ctx)
        , generator(::move(gen))
    {}

    ~AsyncExecution()
    {
        // ~fetch_task deletes the suspended coro awaiting the generator
        // ~generator deletes the suspended generator coro. Unwinding the frame may block.
    }

    bool canFetchMore() const override
    { return !iterator || *iterator != generator.end(); }

    void fetchMore() override
    {
        fetch_task = fetchMoreTask();
    }

    // void cancel() override
    // {
    //    // Deleting the generator, forces coroutine frame destruction and as such MAY BLOCK
    //    // because the coroutine implementation deliberately does so, e.g. to join a thread or
    //    // such.
    //    // Since it must not block, deleting the generator on cancel is not an option.
    // }

    QCoro::Task<> fetchMoreTask()
    {
        try {

            if (iterator)
                co_await ++(*iterator);
            else
                iterator = co_await generator.begin();

            if (context.isValid() && *iterator != generator.end())
                results.add(context.handler(), ::move(**iterator));

        } catch (const exception &e) {
            iterator = generator.end();
            WARN << u"AsyncGeneratorQueryHandler threw exception:\n"_s << e.what();
        }
        catch (...)
        {
            iterator = generator.end();
            WARN << u"AsyncGeneratorQueryHandler threw unknown exception."_s;
        }
        emit fetchFinished();
    }
};

AsyncGeneratorQueryHandler::~AsyncGeneratorQueryHandler() {}

unique_ptr<QueryExecution> AsyncGeneratorQueryHandler::execution(QueryContext ctx)
{ return make_unique<AsyncExecution>(ctx, items(ctx)); }

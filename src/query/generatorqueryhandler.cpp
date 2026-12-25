// Copyright (c) 2023-2025 Manuel Schneider

#include "generatorqueryhandler.h"
#include "logging.h"
#include <QCoroGenerator>
#include <QFutureWatcher>
#include <QtConcurrentRun>
#include <albert/queryexecution.h>
using namespace Qt::StringLiterals;
using namespace albert;
using namespace std;

GeneratorQueryHandler::~GeneratorQueryHandler() {}

class GeneratorQueryHandlerExecution final : public QueryExecution
{
    QFutureWatcher<vector<shared_ptr<Item>>> watcher;
    GeneratorQueryHandler &handler;
    optional<ItemGenerator> generator;
    optional<ItemGenerator::iterator> iterator;
    bool at_end = false;

public:

    GeneratorQueryHandlerExecution(QueryContext &ctx, GeneratorQueryHandler &h)
        : QueryExecution(ctx)
        , handler(h)
    {
        connect(&watcher, &QFutureWatcher<void>::finished,
                this, &GeneratorQueryHandlerExecution::onFetchFinished);
    }

    ~GeneratorQueryHandlerExecution()
    {
        if (!watcher.isFinished())
        {
            DEBG << QString("Busy wait on query: #%1").arg(id);
            watcher.waitForFinished();
        }
    }

    bool canFetchMore() const override { return !at_end; }

    void fetchMore() override
    {
        watcher.setFuture(QtConcurrent::run([this] -> vector<shared_ptr<Item>>
        {
            // `items()` could also be a regular function that returns a generator.
            // This function should as well run in the thread.
            if (!generator)
                generator.emplace(handler.items(context));

            if (iterator)
                ++*iterator;
            else
                iterator = generator->begin();

            if (*iterator != generator->end())
                return ::move(**iterator);
            return {};
        }));
    }

    void onFetchFinished()
    {
        if (context.isValid())
            try {
                try {
                    auto items = watcher.future().takeResult();
                    at_end = *iterator == generator->end();
                    results.add(handler, ::move(items));
                } catch (const QUnhandledException &que) {
                    if (que.exception())
                        rethrow_exception(que.exception());
                    else
                        throw runtime_error("QUnhandledException::exception() returned nullptr.");
                }
            } catch (const exception &e) {
                at_end = true;
                WARN << u"GeneratorQueryHandler threw exception:\n"_s << e.what();
            } catch (...) {
                at_end = true;
                WARN << u"GeneratorQueryHandler threw unknown exception."_s;
            }

        emit fetchFinished();
    }
};

unique_ptr<QueryExecution> GeneratorQueryHandler::execution(QueryContext &ctx)
{ return make_unique<GeneratorQueryHandlerExecution>(ctx, *this); }


// -------------------------------------------------------------------------------------------------
// Future queryhandler implementation. Based on AsyncGeneratorQueryHandler.
// -------------------------------------------------------------------------------------------------

// // This type is required because deleting coroutines simply cleans up the stack frame and QCoro does
// // not provide any kind of clean up facilities. When not making sure to wait for the threads to
// // finish before the stack frame is unwound segfaults may appear due to the thread accessing already
// // freed memory. So this class makes sure bind the lifetime of the coroutine to the lifetime of the
// // thread.
// template<typename T>
// struct BlockingFutureDeleter {
//     void operator()(QFutureWatcher<T>* watcher)
//     {
//         if (watcher)
//         {
//             if (!watcher->isFinished())
//                 watcher->waitForFinished();
//             watcher->~QFutureWatcher<T>();
//         }
//     }
// };

// AsyncItemGenerator GeneratorQueryHandler::asyncItemGenerator(Query &query)
// {
//     ItemGenerator sync_gen = itemGenerator(query);
//     ItemGenerator::iterator it = sync_gen.end();
//     unique_ptr<QFutureWatcher<void>, BlockingFutureDeleter<void>> watcher(new QFutureWatcher<void>());

//     struct V
//     {Query &query;
//         V(Query &query) :
//             query(query)
//         {}
//         ~V() { CRIT << "Destroying asyncItemGenerator coroutine for query " << query.string(); }
//     } v(query);

//     auto task = qCoro(watcher.get(), &QFutureWatcher<void>::finished);

//     // https://github.com/qcoro/qcoro/issues/312
//     watcher->setFuture(QtConcurrent::run([&] {


//         CRIT << "sync_gen.begin()";

// it = sync_gen.begin(); }));
//     co_await task;

//     while (it != sync_gen.end()) {
//         auto items =  ::move(*it);
//         CRIT << "Yielding batch of size" << items.size() << "for query " << query.string();
//         co_yield ::move(items);

//         // https://github.com/qcoro/qcoro/issues/312
//         watcher->setFuture(QtConcurrent::run([&] {

//         CRIT << "it++";
//             ++it; }));
//         co_await task;
//     }
//     CRIT << "END asyncItemGenerator";
// }

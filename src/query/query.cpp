// Copyright (c) 2023-2024 Manuel Schneider

#include "query.h"
#include "logging.h"
#include "queryexecution.h"
#include "queryhandler.h"
#include <utility>
using namespace albert::detail;
using namespace Qt::StringLiterals;
using namespace std;

Query::Query(QString trigger,
             QString string,
             QueryHandler &handler,
             vector<QueryResult> &&fallbacks,
             UsageScoring usage_scoring) :
    usage_scoring_(::move(usage_scoring)),
    handler_(handler),
    trigger_(::move(trigger)),
    string_(::move(string)),
    synopsis_(handler_.synopsis(string_))
{
    fallbacks_.add(::move(fallbacks));

    execution_ = handler_.execution(*this);

    connect(execution_.get(), &QueryExecution::fetchFinished,
            this, &Query::finishFetch, Qt::QueuedConnection);
}

Query::~Query()
{
    disconnect(execution_.get(), nullptr, this, nullptr);
    cancel();
}

const albert::UsageScoring &Query::usageScoring() const { return usage_scoring_; }

QString Query::trigger() const { return trigger_; }

QString Query::query() const { return string_; }

QString Query::synopsis() const { return synopsis_; }

bool Query::isActive() const { return fetch_state_ != FetchState::Idle; }

bool Query::canFetchMore() const
{
    if (!isValid())
        return false;
    if (isActive())
        return !fetch_pending_;

    try { return execution_->canFetchMore(); }
    catch (const exception &e) { WARN << "QueryExecution::canFetchMore threw:" << e.what(); }
    catch (...) { WARN << "QueryExecution::canFetchMore threw an unknown exception."; }
    return false;
}

void Query::fetchMore()
{
    if (!canFetchMore())
        return;

    if (isActive())
    {
        fetch_pending_ = true;
        return;
    }

    fetch_state_ = FetchState::Starting;
    fetch_timer_.start();
    DEBG << u"Fetch started (#%1)"_s.arg(execution_->id);
    emit activeChanged(true);

    if (isValid())
    {
        fetch_state_ = FetchState::Running;
        try {
            execution_->fetchMore();
            return;
        }
        catch (const exception &e) { WARN << "QueryExecution::fetchMore threw:" << e.what(); }
        catch (...) { WARN << "QueryExecution::fetchMore threw an unknown exception."; }
    }

    fetch_pending_ = false;
    finishFetch();
}

void Query::finishFetch()
{
    if (!isActive())
        return;

    DEBG << u"Fetch finished (#%1) after %2 ms"_s.arg(execution_->id).arg(fetch_timer_.elapsed());
    const bool fetch_pending = exchange(fetch_pending_, false);
    fetch_state_ = FetchState::Idle;
    emit activeChanged(false);

    if (fetch_pending && !isActive())
        fetchMore();
}

albert::QueryResults &Query::matches() { return execution_->results; }

albert::QueryResults &Query::fallbacks() { return fallbacks_; }

albert::QueryHandler &Query::handler() const { return handler_; }

bool Query::isValid() const { return valid_; }

void Query::cancel()
{
    fetch_pending_ = false;
    if (!valid_.exchange(false) || fetch_state_ != FetchState::Running)
        return;

    try { execution_->cancel(); }
    catch (const exception &e) { WARN << "QueryExecution::cancel threw:" << e.what(); }
    catch (...) { WARN << "QueryExecution::cancel threw an unknown exception."; }
}

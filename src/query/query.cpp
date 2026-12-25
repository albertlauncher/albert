// Copyright (c) 2023-2024 Manuel Schneider

#include "query.h"
#include "queryexecution.h"
#include "queryhandler.h"
#include <utility>
using namespace albert::detail;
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

    // CRUCIAL: Instantiate execution here.
    // Do NOT construct the exection before query instance is constructed completely.
    // `QueryExecution`s use `Query` which has to be valid throughout their entire lifetime.
    // Note: While creating `Private` `Query::d` is not yet assigned.
    execution_ = handler_.execution(*this);
    active_ = execution_->isActive();

    connect(execution_.get(), &QueryExecution::activeChanged, this, [this](bool active) {
        if (active)
            setActive(true);
        else
            // Let the execution finish before observers can start another fetch.
            QMetaObject::invokeMethod(this, [this] { setActive(false); }, Qt::QueuedConnection);
    });
}

Query::~Query()
{
    valid_ = false;
    disconnect(execution_.get(), nullptr, this, nullptr);
}

const albert::UsageScoring &Query::usageScoring() const { return usage_scoring_; }

QString Query::trigger() const { return trigger_; }

QString Query::query() const { return string_; }

QString Query::synopsis() const { return synopsis_; }

bool Query::isActive() const { return active_; }

bool Query::canFetchMore() const
{
    if (!isValid())
        return false;
    if (isActive())
        return !fetch_pending_;
    return execution_->canFetchMore();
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

    execution_->fetchMore();
}

void Query::setActive(bool active)
{
    if (active_ == active)
        return;

    const bool fetch_pending = !active && exchange(fetch_pending_, false);
    active_ = active;
    emit activeChanged(active);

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
    if (valid_)
    {
        valid_ = false;
        execution_->cancel();
    }
}

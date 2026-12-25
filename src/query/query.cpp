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
    synopsis_(handler_.synopsis(string_)),
    fallbacks_(*this)
{
    fallbacks_.add(::move(fallbacks));

    // CRUCIAL: Instantiate execution here.
    // Do NOT construct the exection before query instance is constructed completely.
    // `QueryExecution`s use `Query` which has to be valid throughout their entire lifetime.
    // Note: While creating `Private` `Query::d` is not yet assigned.
    execution_ = handler_.execution(*this);

    connect(execution_.get(), &QueryExecution::activeChanged, this, &Query::activeChanged);
}

Query::~Query()
{
    valid_ = false;
    disconnect(execution_.get(), &QueryExecution::activeChanged, this, &Query::activeChanged);
}

const albert::UsageScoring &Query::usageScoring() const { return usage_scoring_; }

QString Query::trigger() const { return trigger_; }

QString Query::query() const { return string_; }

QString Query::synopsis() const { return synopsis_; }

bool Query::isActive() const { return execution_->isActive(); }

bool Query::canFetchMore() const { return isValid() && execution_->canFetchMore(); }

void Query::fetchMore()
{
    if (isValid())
        execution_->fetchMore();
}

albert::QueryResults &Query::matches() { return execution_->results; }

albert::QueryResults &Query::fallbacks() { return fallbacks_; }

albert::QueryHandler &Query::handler() const { return handler_; }

bool Query::isValid() const { return valid_; }

void Query::cancel()
{
    if (valid_)
    {
        valid_ = false;
        execution_->cancel();
    }
}

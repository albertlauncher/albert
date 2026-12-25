// Copyright (c) 2023-2026 Manuel Schneider

#include "querycontext.h"
#include "query.h"
using namespace albert;

QueryContext::QueryContext(const detail::Query &query) : query_(query) {}

bool QueryContext::isValid() const { return query_.isValid(); }

uint QueryContext::id() const { return query_.id_; }

const QString &QueryContext::trigger() const { return query_.trigger_; }

const QString &QueryContext::query() const
{
    static const QString empty;
    return empty_query_ ? empty : query_.string_;
}

const QueryHandler &QueryContext::handler() const { return query_.handler(); }

const UsageScoring &QueryContext::usageScoring() const { return query_.usage_scoring_; }

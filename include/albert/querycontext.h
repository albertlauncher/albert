// SPDX-FileCopyrightText: 2025 Manuel Schneider
// SPDX-License-Identifier: MIT

#pragma once
#include <QString>
#include <albert/export.h>

class GlobalQueryExecution;

namespace albert
{
namespace detail { class Query; }
class QueryHandler;
class UsageScoring;

///
/// A copyable view of an active query, valid for the lifetime of that query.
///
/// \ingroup core_query
///
class ALBERT_EXPORT QueryContext
{
public:
    QueryContext(const detail::Query &query);

    /// Returns `true` if the query is valid; `false` if it has been cancelled.
    ///
    /// This function is thread-safe.
    bool isValid() const;

    /// Returns the identifier of this query.
    uint id() const;

    /// Returns the handler of this query.
    const QueryHandler &handler() const;

    /// Returns the trigger string of the query.
    const QString &trigger() const;

    /// Returns the query string of the query.
    const QString &query() const;

    /// Returns the usage scoring.
    const UsageScoring &usageScoring() const;

    operator const QString &() const { return query(); }
    operator bool() const { return isValid(); }
    operator const UsageScoring &() const { return usageScoring(); }

private:
    const detail::Query &query_;
    bool empty_query_ = false;
    friend class ::GlobalQueryExecution;
};

}

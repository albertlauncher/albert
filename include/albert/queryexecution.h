// SPDX-FileCopyrightText: 2025 Manuel Schneider
// SPDX-License-Identifier: MIT

#pragma once
#include <QObject>
#include <albert/export.h>
#include <albert/querycontext.h>
#include <albert/queryresults.h>

namespace albert
{

///
/// Abstract asynchronous query execution interface.
///
/// Fetches query results on demand. The query tracks whether a fetch is in progress.
///
/// \ingroup core_query
///
class ALBERT_EXPORT QueryExecution : public QObject
{
    Q_OBJECT

public:

    /// Constructs a query execution for _context_
    QueryExecution(QueryContext &context);

    /// The unique id of this query execution.
    const uint id;

    /// The query context of this query execution.
    QueryContext &context;

    /// The results of this query.
    QueryResults results;

    /// Returns `true` if there are more results to fetch, otherwise returns `false`.
    /// Called only for a valid query with no fetch in progress.
    virtual bool canFetchMore() const = 0;

    /// Starts a fetch without blocking. Called only when canFetchMore() returns `true`.
    /// Publish all results for the fetch before emitting fetchFinished().
    virtual void fetchMore() = 0;

    /// Optionally cancels the running fetch without blocking.
    /// The query context is already invalid when this is called.
    virtual void cancel() {}

signals:

    /// Emitted once for every fetch, including when it fails or is cancelled.
    void fetchFinished();

};

}  // namespace albert

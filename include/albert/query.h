// SPDX-FileCopyrightText: 2025 Manuel Schneider
// SPDX-License-Identifier: MIT

#pragma once
#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <albert/export.h>
#include <albert/querycontext.h>
#include <albert/queryresults.h>
#include <albert/usagescoring.h>
#include <atomic>
#include <memory>
#include <vector>
class QueryEngine;
namespace albert
{
class QueryHandler;
class QueryExecution;
}

namespace albert::detail
{

class ALBERT_EXPORT Query : public QObject
{
    Q_OBJECT

public:
    Query(QString trigger,
          QString string,
          QueryHandler &handler,
          std::vector<albert::QueryResult> &&fallbacks,
          UsageScoring usage_scoring);

    ~Query() override;

    QString trigger() const;
    QString query() const;
    QString synopsis() const;

    QueryHandler &handler() const;

    bool isValid() const;
    bool isActive() const;
    bool canFetchMore() const;
    void fetchMore();
    void cancel();

    QueryResults &matches();
    QueryResults &fallbacks();

signals:
    void activeChanged(bool active);

private:
    void finishFetch();

    enum class FetchState { Idle, Starting, Running };

    uint id_;
    UsageScoring usage_scoring_;
    std::atomic_bool valid_ = true;
    QueryHandler &handler_;
    QString trigger_;
    QString string_;
    QString synopsis_;
    FetchState fetch_state_ = FetchState::Idle;
    bool fetch_pending_ = false;
    QElapsedTimer fetch_timer_;
    QueryResults fallbacks_;
    std::unique_ptr<QueryExecution> execution_;

    friend class albert::QueryContext;
};

}

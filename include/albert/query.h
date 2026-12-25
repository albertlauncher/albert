// SPDX-FileCopyrightText: 2025 Manuel Schneider
// SPDX-License-Identifier: MIT

#pragma once
#include <QObject>
#include <QString>
#include <albert/export.h>
#include <albert/querycontext.h>
#include <memory>
#include <vector>
class QueryEngine;
namespace albert
{
class QueryHandler;
class QueryResult;
class QueryResults;
}

namespace albert::detail
{

class ALBERT_EXPORT Query : public QObject, public albert::QueryContext
{
    Q_OBJECT

public:
    Query(QString trigger,
          QString string,
          QueryHandler &handler,
          std::vector<albert::QueryResult> &&fallbacks,
          UsageScoring usage_scoring);

    ~Query() override;

    QString trigger() const override;
    QString query() const override;
    QString synopsis() const;

    QueryHandler &handler() const override;

    bool isValid() const override;
    bool isActive() const;
    bool canFetchMore() const;
    void fetchMore();
    void cancel();

    const UsageScoring &usageScoring() const override;

    QueryResults &matches();
    QueryResults &fallbacks();

signals:
    void activeChanged(bool active);

private:
    class Private;
    std::unique_ptr<Private> d;
};

}

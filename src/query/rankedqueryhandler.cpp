// Copyright (c) 2023-2025 Manuel Schneider

#include "rankedqueryhandler.h"
#include "usagescoring.h"
#include <QCoroGenerator>
using namespace albert;
using namespace std;

RankedQueryHandler::~RankedQueryHandler() {}

ItemGenerator RankedQueryHandler::items(QueryContext ctx)
{ return GeneratorQueryHandler::lazySort(rankItems(ctx), ctx.usageScoring()); }

ItemGenerator RankedQueryHandler::lazySort(vector<RankItem> rank_items)
{ return GeneratorQueryHandler::lazySort(::move(rank_items)); }

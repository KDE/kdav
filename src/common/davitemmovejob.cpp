/*
    SPDX-FileCopyrightText: 2026 Dominique Michel <dominique.michel@enioka.com>

    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "davitemmovejob.h"
#include "davjobbase_p.h"

#include "daverror.h"
#include "davitem.h"
#include "davmanager_p.h"
#include "davpushdontnotify.h"
#include "davurl.h"

#include <QNetworkReply>
#include <QNetworkRequest>

using namespace KDAV;

namespace KDAV
{
class DavItemMoveJobPrivate : public DavJobBasePrivate
{
public:
    void davJobFinished(QNetworkReply *reply);

    DavItem mItem;
    QUrl mDestination;

    DavItem mFreshItem;
    int mFreshResponseCode = -1;
    DavPushDontNotify mPushDontNotify;
};
}

DavItemMoveJob::DavItemMoveJob(const DavItem &item, const QUrl &destination, QObject *parent)
    : DavJobBase(new DavItemMoveJobPrivate, parent)
{
    Q_D(DavItemMoveJob);
    d->mItem = item;
    d->mDestination = destination;
}

void DavItemMoveJob::setPushDontNotify(const DavPushDontNotify &dontNotify)
{
    Q_D(DavItemMoveJob);
    d->mPushDontNotify = dontNotify;
}

DavPushDontNotify DavItemMoveJob::pushDontNotify() const
{
    Q_D(const DavItemMoveJob);
    return d->mPushDontNotify;
}

void DavItemMoveJob::start()
{
    Q_D(DavItemMoveJob);
    auto request = QNetworkRequest(d->mItem.url().url());
    request.setHeader(QNetworkRequest::UserAgentHeader, DavManager::self()->userAgent());
    request.setRawHeader("Destination", d->mDestination.url().toUtf8());
    request.setRawHeader("Overwrite", "T");
    if (!d->mPushDontNotify.isNull()) {
        request.setRawHeader(d->mPushDontNotify.davHeaderName().toUtf8(), d->mPushDontNotify.davHeaderValue().toUtf8());
    }

    auto reply = DavManager::self()->networkAccessManager()->sendCustomRequest(request, "MOVE");
    reply->setParent(this);
    connect(reply, &QNetworkReply::finished, this, [d, reply]() {
        d->davJobFinished(reply);
    });
}

void DavItemMoveJobPrivate::davJobFinished(QNetworkReply *reply)
{
    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        const int responseCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();

        setLatestResponseCode(responseCode);
        setError(ERR_ITEMMOVE);
        setJobErrorText(replyErrorString(reply));
        setJobError(reply->error());
        setErrorTextFromDavError();
    }

    emitResult();
}

#include "moc_davitemmovejob.cpp"

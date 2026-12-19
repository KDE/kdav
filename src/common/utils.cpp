/*
    SPDX-FileCopyrightText: 2010 Tobias Koenig <tokoe@kde.org>

    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "utils_p.h"

#include "davpushsupport.h"
#include "enums.h"
#include "libkdav_debug.h"

#include <QNetworkReply>
#include <QString>

using namespace KDAV;

QDomElement Utils::firstChildElementNS(const QDomElement &parent, const QString &namespaceUri, const QString &tagName)
{
    for (QDomNode child = parent.firstChild(); !child.isNull(); child = child.nextSibling()) {
        if (child.isElement()) {
            const QDomElement elt = child.toElement();
            if (tagName.isEmpty() || (elt.tagName() == tagName && elt.namespaceURI() == namespaceUri)) {
                return elt;
            }
        }
    }

    return QDomElement();
}

QDomElement Utils::nextSiblingElementNS(const QDomElement &element, const QString &namespaceUri, const QString &tagName)
{
    for (QDomNode sib = element.nextSibling(); !sib.isNull(); sib = sib.nextSibling()) {
        if (sib.isElement()) {
            const QDomElement elt = sib.toElement();
            if (tagName.isEmpty() || (elt.tagName() == tagName && elt.namespaceURI() == namespaceUri)) {
                return elt;
            }
        }
    }

    return QDomElement();
}

Privileges Utils::extractPrivileges(const QDomElement &element)
{
    Privileges final = None;
    QDomElement privElement = firstChildElementNS(element, QStringLiteral("DAV:"), QStringLiteral("privilege"));

    while (!privElement.isNull()) {
        QDomElement child = privElement.firstChildElement();

        while (!child.isNull()) {
            final |= parsePrivilege(child);
            child = child.nextSiblingElement();
        }

        privElement = Utils::nextSiblingElementNS(privElement, QStringLiteral("DAV:"), QStringLiteral("privilege"));
    }

    return final;
}

Privileges Utils::parsePrivilege(const QDomElement &element)
{
    Privileges final = None;

    if (!element.childNodes().isEmpty()) {
        // This is an aggregate privilege, parse each of its children
        QDomElement child = element.firstChildElement();
        while (!child.isNull()) {
            final |= parsePrivilege(child);
            child = child.nextSiblingElement();
        }
    } else {
        // This is a normal privilege
        const QString privname = element.localName();

        if (privname == QLatin1String("read")) {
            final |= KDAV::Read;
        } else if (privname == QLatin1String("write")) {
            final |= KDAV::Write;
        } else if (privname == QLatin1String("write-properties")) {
            final |= KDAV::WriteProperties;
        } else if (privname == QLatin1String("write-content")) {
            final |= KDAV::WriteContent;
        } else if (privname == QLatin1String("unlock")) {
            final |= KDAV::Unlock;
        } else if (privname == QLatin1String("read-acl")) {
            final |= KDAV::ReadAcl;
        } else if (privname == QLatin1String("read-current-user-privilege-set")) {
            final |= KDAV::ReadCurrentUserPrivilegeSet;
        } else if (privname == QLatin1String("write-acl")) {
            final |= KDAV::WriteAcl;
        } else if (privname == QLatin1String("bind")) {
            final |= KDAV::Bind;
        } else if (privname == QLatin1String("unbind")) {
            final |= KDAV::Unbind;
        } else if (privname == QLatin1String("all")) {
            final |= KDAV::All;
        }
    }

    return final;
}

std::optional<DavPushSupport> Utils::extractDavPushSupport(const QDomElement &element)
{
    constexpr auto davPushNS = QLatin1StringView("https://bitfire.at/webdav-push");
    const auto topicElt = firstChildElementNS(element, davPushNS, QStringLiteral("topic"));
    const auto transportsElt = firstChildElementNS(element, davPushNS, QStringLiteral("transports"));
    // TODO: supported-triggers is missing from the nextcloud reference implementation, let's ignore it for now

    if (topicElt.isNull() || transportsElt.isNull()) {
        return {};
    }

    const auto webPushElt = firstChildElementNS(transportsElt, davPushNS, QStringLiteral("web-push"));
    if (webPushElt.isNull()) {
        return {};
    }
    const auto vapidPubKeyElt = firstChildElementNS(webPushElt, davPushNS, QStringLiteral("vapid-public-key"));
    if (vapidPubKeyElt.isNull()) {
        return {};
    }

    auto res = DavPushSupport();
    res.setTopic(topicElt.text());
    res.setVapidPublicKey(vapidPubKeyElt.text().toUtf8());
    return res;
}

QUrl Utils::urlFromHref(const QUrl &baseUrl, const QString &href)
{
    if (href.startsWith(QLatin1Char('/'))) {
        QUrl url = baseUrl;
        url.setPath(href, QUrl::TolerantMode);
        return url;
    }
    return QUrl::fromUserInput(href);
}

bool Utils::isInSameCollection(const QUrl &url1, const QUrl &url2)
{
    // Compare decoded paths, the server may percent-encode differently (e.g. "%40" for "@")
    const auto collectionPath = [](const QUrl &url) {
        return url.adjusted(QUrl::RemoveFilename).path(QUrl::FullyDecoded);
    };
    return url1.matches(url2, QUrl::RemovePath | QUrl::RemoveUserInfo | QUrl::RemoveQuery | QUrl::RemoveFragment)
        && collectionPath(url1) == collectionPath(url2);
}

QUrl Utils::locationUrl(const QNetworkReply *reply)
{
    // QNetworkReply::header(LocationHeader) drops a Location without a scheme
    const QByteArray location = reply->rawHeader("location");
    if (location.isEmpty()) {
        return reply->url();
    }
    const QUrl url = QUrl::fromEncoded(location);
    if (!url.isValid()) {
        qCWarning(KDAV_LOG) << "Invalid Location header" << location;
        return reply->url();
    }
    const QUrl requestUrl = reply->url();
    const QUrl resolved = requestUrl.resolved(url);

    // The server may percent-encode the Location differently from its hrefs ("%40" vs "@").
    // Keep the encoding of the request URL, which callers built from those hrefs.
    if (!isInSameCollection(resolved, requestUrl)) {
        return resolved;
    }
    if (resolved.fileName(QUrl::FullyDecoded) == requestUrl.fileName(QUrl::FullyDecoded)) {
        return requestUrl;
    }
    QUrl renamed = requestUrl.adjusted(QUrl::RemoveFilename | QUrl::RemoveQuery | QUrl::RemoveFragment);
    renamed.setPath(renamed.path(QUrl::FullyEncoded) + resolved.fileName(QUrl::FullyEncoded), QUrl::TolerantMode);
    return renamed;
}

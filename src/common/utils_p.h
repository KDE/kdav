/*
    SPDX-FileCopyrightText: 2010 Tobias Koenig <tokoe@kde.org>

    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#ifndef KDAV_DAVUTILS_P_H
#define KDAV_DAVUTILS_P_H

#include "enums.h"

#include <QDomElement>
#include <QUrl>

#include <optional>

class QNetworkReply;

namespace KDAV
{
class DavPushSupport;
}

namespace KDAV
{
namespace Utils
{
/*!
 * \internal
 * Returns the first child element of @p parent that has the given @p tagName and is part of the @p namespaceUri.
 */
[[nodiscard]] QDomElement firstChildElementNS(const QDomElement &parent, const QString &namespaceUri, const QString &tagName);

/*!
 * \internal
 * Returns the next sibling element of @p element that has the given @p tagName and is part of the @p namespaceUri.
 */
[[nodiscard]] QDomElement nextSiblingElementNS(const QDomElement &element, const QString &namespaceUri, const QString &tagName);

/*!
 * \internal
 * Extracts privileges from @p element. The <privilege/> tags are expected to be first level children of @p element.
 */
[[nodiscard]] Privileges extractPrivileges(const QDomElement &element);

/*!
 * \internal
 * Parses a single <privilege/> tag and returns the final Privileges.
 */
[[nodiscard]] Privileges parsePrivilege(const QDomElement &element);

/*!
 * \internal
 * Extracts DavPushSupport from @p element, element being a <prop> tag.
 *
 * \since 6.29
 */
[[nodiscard]] std::optional<DavPushSupport> extractDavPushSupport(const QDomElement &element);

/*!
 * \internal
 * Returns the URL for @p href, from a DAV:href element or a header:
 * a path is set on @p baseUrl, anything else is taken as a complete URL.
 */
[[nodiscard]] QUrl urlFromHref(const QUrl &baseUrl, const QString &href);

/*!
 * \internal
 * Returns true if @p url1 and @p url2 are on the same server and in the same collection,
 * even if their paths are percent-encoded differently.
 */
[[nodiscard]] bool isInSameCollection(const QUrl &url1, const QUrl &url2);

/*!
 * \internal
 * Returns the URL given by the Location header of @p reply, resolved against the request URL,
 * or the request URL if there is no Location header.
 * When the Location is in the same collection as the request URL, the result keeps the encoding of the request URL's collection;
 * the file name comes from the Location.
 */
[[nodiscard]] QUrl locationUrl(const QNetworkReply *reply);
}
}

#endif

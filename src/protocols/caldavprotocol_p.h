/*
    SPDX-FileCopyrightText: 2009 Grégory Oestreicher <greg@kamago.net>

    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#ifndef KDAV_CALDAVPROTOCOL_H
#define KDAV_CALDAVPROTOCOL_H

#include "common/davmultigetprotocol_p.h"

class CaldavProtocol : public KDAV::DavMultigetProtocol
{
public:
    CaldavProtocol();
    [[nodiscard]] bool supportsPrincipals() const override;
    [[nodiscard]] bool useReport() const override;
    [[nodiscard]] bool useMultiget() const override;
    [[nodiscard]] QString principalHomeSet() const override;
    [[nodiscard]] QString principalHomeSetNS() const override;
    [[nodiscard]] KDAV::XMLQueryBuilder::Ptr collectionsQuery() const override;
    [[nodiscard]] bool containsCollection(const QDomElement &propElem) const override;
    [[nodiscard]] QList<KDAV::XMLQueryBuilder::Ptr> itemsQueries() const override;
    [[nodiscard]] KDAV::XMLQueryBuilder::Ptr itemsReportQuery(const QStringList &urls) const override;
    [[nodiscard]] QString responseNamespace() const override;
    [[nodiscard]] QString dataTagName() const override;

    [[nodiscard]] KDAV::DavCollection::ContentTypes collectionContentTypes(const QDomElement &propstat) const override;

    void writeMkCol(QXmlStreamWriter &writer, KDAV::DavCollection &collection) const override;
};

#endif

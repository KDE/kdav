/*
    SPDX-FileCopyrightText: 2009 Grégory Oestreicher <greg@kamago.net>

    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#ifndef GROUPDAVPROTOCOL_H
#define GROUPDAVPROTOCOL_H

#include "common/davprotocolbase_p.h"

class GroupdavProtocol : public KDAV::DavProtocolBase
{
public:
    GroupdavProtocol();
    [[nodiscard]] bool supportsPrincipals() const override;
    [[nodiscard]] bool useReport() const override;
    [[nodiscard]] bool useMultiget() const override;
    [[nodiscard]] KDAV::XMLQueryBuilder::Ptr collectionsQuery() const override;
    [[nodiscard]] bool containsCollection(const QDomElement &propElem) const override;
    [[nodiscard]] QList<KDAV::XMLQueryBuilder::Ptr> itemsQueries() const override;

    [[nodiscard]] KDAV::DavCollection::ContentTypes collectionContentTypes(const QDomElement &propstat) const override;
};

#endif

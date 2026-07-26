// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#ifndef QSVGDEPENDENCYPROVIDER_P_H
#define QSVGDEPENDENCYPROVIDER_P_H

//
//  W A R N I N G
//  -------------
//
// This file is not part of the Qt API.  It exists purely as an
// implementation detail.  This header file may change from version to
// version without notice, or even be removed.
//
// We mean it.
//

#include "qtsvgglobal.h"
#include "qtsvgglobal_p.h"
#include "qsvgnode_p.h"

#include <QMap>
#include <QString>

#include <unordered_map>
#include <memory>

class QSvgDocument;

QT_BEGIN_NAMESPACE

class QSvgDependencyProvider
{
private:
    QMap<QString, QSvgDocument *> m_announcements;
    std::unordered_map<QString, std::unique_ptr<QSvgDocument>> m_documents;

public:
    QSvgDependencyProvider();
    virtual ~QSvgDependencyProvider();

    void announceUnresolved(const QString &file, QSvgDocument *document);

    QSvgNode *loadFragment(const QString &file, const QString &fragment, QtSvg::Options options,
                           QtSvg::AnimatorType type);
};

QT_END_NAMESPACE

#endif // QSVGDEPENDENCYPROVIDER_P_H

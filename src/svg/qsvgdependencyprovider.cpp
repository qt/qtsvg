// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#include "qsvgdependencyprovider_p.h"

#include "qsvgdocument_p.h"

#include <QDir>
#include <QLoggingCategory>

QT_BEGIN_NAMESPACE

Q_LOGGING_CATEGORY(lcQSvgDependencyProvider, "qt.svg")

QSvgDependencyProvider::QSvgDependencyProvider() = default;

QSvgDependencyProvider::~QSvgDependencyProvider()
{
     Q_ASSERT(m_announcements.count() <= 1);
}

void QSvgDependencyProvider::announceUnresolved(const QString &file, QSvgDocument *document)
{
    const auto &cleanPath = QDir::cleanPath(file);
    Q_ASSERT(!m_announcements.contains(cleanPath));
    m_announcements[cleanPath] = document;
}

QSvgNode *QSvgDependencyProvider::loadFragment(const QString &file, const QString &fragment,
                                               QtSvg::Options options, QtSvg::AnimatorType type)
{
    const auto &cleanPath = QDir::cleanPath(file);

    if (const auto it = m_announcements.constFind(cleanPath); it != m_announcements.cend())
        return it.value()->namedNode(fragment);

    if (const auto it = m_documents.find(cleanPath); it != m_documents.cend())
        return it->second->namedNode(fragment);

    auto& entry = m_documents[cleanPath];
    entry = std::make_unique<QSvgDocument>(options, type);

    if (options.testFlag(QtSvg::AssumeTrustedSource)) {
        auto document = QSvgDocument::load(cleanPath, options, type, this);
        m_announcements.remove(cleanPath);
        if (document) {
            qCInfo(lcQSvgDependencyProvider) << "Load external document from" << cleanPath;
            entry = std::move(document);
        }
    }

    return entry->namedNode(fragment);
}

QT_END_NAMESPACE

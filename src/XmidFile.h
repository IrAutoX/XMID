#pragma once
#include "ModelDocument.h"
class XmidFile {
public:
    static constexpr quint32 CurrentVersion = 1;
    static bool save(const QString &path, const XmidDocument &document, QString &error);
    static bool load(const QString &path, XmidDocument &document, QString &error);
};

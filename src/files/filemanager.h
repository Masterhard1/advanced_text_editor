#pragma once

#include <QString>

class QTextEdit;

class FileManager
{
public:
    enum class Format { Unknown, PlainText, Html };

    static Format formatForPath(const QString &path);
    static QString fileFilter();
    static QString formatDisplayName(Format format);

    void newDocument(QTextEdit *editor) const;
    bool open(const QString &path, QTextEdit *editor, QString *errorMessage) const;
    bool save(const QString &path, QTextEdit *editor, QString *errorMessage) const;
};
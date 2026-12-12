#pragma once

#include <QString>

class QWidget;

class DocumentValidator
{
public:
    enum class Status { Ok, NotFound, NotReadable, Binary, Corrupted };

    struct Result {
        Status status = Status::Ok;
        QString message;
    };

    Result validateFile(const QString &path) const;

    static QString statusMessage(const Result &result);

    enum class PromptChoice { Save, Discard, Cancel };
    static PromptChoice promptUnsavedChanges(QWidget *parent);

private:
    static Result checkReadable(const QString &path);
    static Result checkContent(const QString &path, const QByteArray &data);
};
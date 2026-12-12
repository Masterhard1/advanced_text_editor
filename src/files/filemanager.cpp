#include "files/filemanager.h"

#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QTextEdit>

FileManager::Format FileManager::formatForPath(const QString &path)
{
    const QString suffix = QFileInfo(path).suffix().toLower();
    if (suffix == QLatin1String("txt"))
        return Format::PlainText;
    if (suffix == QLatin1String("html") || suffix == QLatin1String("htm"))
        return Format::Html;
    return Format::Unknown;
}

QString FileManager::fileFilter()
{
    return QStringLiteral("Текст и HTML (*.txt *.html *.htm);;Текстовые файлы (*.txt);"
                          "HTML-документы (*.html *.htm);;Все файлы (*)");
}

QString FileManager::formatDisplayName(Format format)
{
    switch (format) {
    case Format::PlainText:
        return QStringLiteral("TXT");
    case Format::Html:
        return QStringLiteral("HTML");
    case Format::Unknown:
    default:
        return QStringLiteral("---");
    }
}

void FileManager::newDocument(QTextEdit *editor) const
{
    editor->clear();
    editor->document()->setModified(false);
}

bool FileManager::open(const QString &path, QTextEdit *editor, QString *errorMessage) const
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (errorMessage)
            *errorMessage = QStringLiteral("Не удалось открыть файл: %1").arg(file.errorString());
        return false;
    }

    const QByteArray data = file.readAll();
    file.close();

    const QString text = QString::fromUtf8(data);
    if (formatForPath(path) == Format::Html) {
        editor->setHtml(text);
    } else {
        QString normalized = text;
        normalized.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
        normalized.replace(QLatin1Char('\r'), QStringLiteral("\n"));
        editor->setPlainText(normalized);
    }

    editor->document()->setModified(false);
    return true;
}

bool FileManager::save(const QString &path, QTextEdit *editor, QString *errorMessage) const
{
    QByteArray content;
    if (formatForPath(path) == Format::Html) {
        content = editor->toHtml().toUtf8();
    } else {
        content = editor->toPlainText().toUtf8();
        content.replace("\n", "\r\n");
    }

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        if (errorMessage)
            *errorMessage =
                QStringLiteral("Не удалось открыть файл для записи: %1").arg(file.errorString());
        return false;
    }

    if (file.write(content) != content.size()) {
        if (errorMessage)
            *errorMessage =
                QStringLiteral("Не удалось записать данные в файл: %1").arg(file.errorString());
        file.cancelWriting();
        return false;
    }

    if (!file.commit()) {
        if (errorMessage)
            *errorMessage = QStringLiteral("Не удалось сохранить файл: %1").arg(file.errorString());
        return false;
    }

    editor->document()->setModified(false);
    return true;
}
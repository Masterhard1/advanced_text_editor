#include "files/filemanager.h"

#include <QFile>
#include <QFileInfo>
#include <QMarginsF>
#include <QPageLayout>
#include <QPrinter>
#include <QSaveFile>
#include <QTextDocument>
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
    // clear()/setPlainText() не сбрасывают историю отмены — без этого Ctrl+Z
    // вернул бы текст предыдущего документа.
    editor->document()->setUndoRedoEnabled(false);
    editor->document()->setUndoRedoEnabled(true);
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

    editor->document()->setUndoRedoEnabled(false);
    editor->document()->setUndoRedoEnabled(true);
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

QString FileManager::exportPdf(const QTextDocument *document, const QString &path,
                               QString *errorMessage) const
{
    QString targetPath = path;
    if (!targetPath.endsWith(QStringLiteral(".pdf"), Qt::CaseInsensitive))
        targetPath += QStringLiteral(".pdf");

    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(targetPath);
    printer.setPageSize(QPageSize(QPageSize::A4));
    printer.setPageMargins(QMarginsF(20, 20, 20, 20), QPageLayout::Millimeter);

    // В Qt6 QTextDocument::print() ничего не возвращает, поэтому успехом
    // считаем наличие непустого файла.
    document->print(&printer);

    const QFileInfo info(targetPath);
    if (!info.exists() || info.size() == 0) {
        if (errorMessage)
            *errorMessage = QStringLiteral("Не удалось экспортировать документ в PDF.");
        return QString();
    }

    return targetPath;
}
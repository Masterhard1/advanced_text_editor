#pragma once

#include <QString>

class QTextDocument;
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

    // Экспорт документа в PDF (A4, поля 20 мм). Расширение .pdf добавляется
    // автоматически. Возвращает итоговый путь или пустую строку при ошибке.
    QString exportPdf(const QTextDocument *document, const QString &path,
                      QString *errorMessage = nullptr) const;
};
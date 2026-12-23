#include "validation/documentvalidator.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMessageBox>

namespace {

bool isValidUtf8(const QByteArray &data)
{
    const uchar *bytes = reinterpret_cast<const uchar *>(data.constData());
    const int size = data.size();
    int i = 0;
    while (i < size) {
        const uchar b = bytes[i];
        int extra = 0;
        if (b <= 0x7F) {
            i += 1;
            continue;
        } else if ((b & 0xE0) == 0xC0) {
            extra = 1;
        } else if ((b & 0xF0) == 0xE0) {
            extra = 2;
        } else if ((b & 0xF8) == 0xF0) {
            extra = 3;
        } else {
            return false;
        }
        if (i + extra >= size)
            return false;
        // Декодируем код-поинт и отсекаем overlong-кодировки, суррогаты
        // UTF-16 и значения за пределами U+10FFFF — формально корректная
        // структура байтов с таким содержимым всё равно считается ошибкой.
        uint cp = b & (0x3F >> extra);
        for (int k = 1; k <= extra; ++k) {
            if ((bytes[i + k] & 0xC0) != 0x80)
                return false;
            cp = (cp << 6) | (bytes[i + k] & 0x3F);
        }
        if ((extra == 1 && cp < 0x80)
                || (extra == 2 && cp < 0x800)
                || (extra == 3 && (cp < 0x10000
                                   || (cp >= 0xD800 && cp <= 0xDFFF)
                                   || cp > 0x10FFFF)))
            return false;
        i += extra + 1;
    }
    return true;
}

}

DocumentValidator::Result DocumentValidator::validateFile(const QString &path) const
{
    const Result readable = checkReadable(path);
    if (readable.status != Status::Ok)
        return readable;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return Result{Status::NotReadable, QString::fromUtf8("Файл не удалось прочитать.")};

    const QByteArray data = file.read(64 * 1024);
    file.close();

    return checkContent(path, data);
}

DocumentValidator::Result DocumentValidator::checkReadable(const QString &path)
{
    const QFileInfo info(path);
    if (!info.exists())
        return Result{Status::NotFound,
                      QString::fromUtf8("Файл не найден: %1").arg(QDir::toNativeSeparators(path))};
    if (!info.isReadable())
        return Result{Status::NotReadable,
                      QString::fromUtf8("Файл недоступен для чтения: %1")
                          .arg(QDir::toNativeSeparators(path))};
    return Result{};
}

DocumentValidator::Result DocumentValidator::checkContent(const QString &path,
                                                          const QByteArray &data)
{
    if (data.contains('\0'))
        return Result{Status::Binary,
                      QString::fromUtf8("Файл похож на бинарный и не поддерживается: %1")
                          .arg(QDir::toNativeSeparators(path))};

    int control = 0;
    for (char c : data) {
        const uchar u = static_cast<uchar>(c);
        if (u < 0x20 && u != '\t' && u != '\n' && u != '\r' && u != '\f' && u != '\b')
            ++control;
    }
    if (!data.isEmpty() && control * 10 > data.size())
        return Result{Status::Binary,
                      QString::fromUtf8("Файл похож на бинарный и не поддерживается: %1")
                          .arg(QDir::toNativeSeparators(path))};

    if (!isValidUtf8(data))
        return Result{Status::Corrupted,
                      QString::fromUtf8("Файл повреждён или содержит недопустимые байты: %1")
                          .arg(QDir::toNativeSeparators(path))};

    return Result{};
}

QString DocumentValidator::statusMessage(const Result &result)
{
    if (!result.message.isEmpty())
        return result.message;
    switch (result.status) {
    case Status::Ok:
        return QString();
    case Status::NotFound:
        return QString::fromUtf8("Файл не найден.");
    case Status::NotReadable:
        return QString::fromUtf8("Файл недоступен для чтения.");
    case Status::Binary:
        return QString::fromUtf8("Файл похож на бинарный и не поддерживается.");
    case Status::Corrupted:
        return QString::fromUtf8("Файл повреждён или содержит недопустимые байты.");
    }
    return QString::fromUtf8("Неизвестная ошибка при проверке файла.");
}

DocumentValidator::PromptChoice DocumentValidator::promptUnsavedChanges(QWidget *parent)
{
    const QMessageBox::StandardButton button = QMessageBox::warning(
        parent,
        QString::fromUtf8("Несохранённые изменения"),
        QString::fromUtf8("У документа есть несохранённые изменения. Сохранить их?"),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Save);

    switch (button) {
    case QMessageBox::Save:
        return PromptChoice::Save;
    case QMessageBox::Discard:
        return PromptChoice::Discard;
    case QMessageBox::Cancel:
    default:
        return PromptChoice::Cancel;
    }
}
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QFile>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QPalette>
#include <QPixmap>
#include <QPushButton>
#include <QSaveFile>
#include <QSettings>
#include <QStyle>
#include <QTextCursor>
#include <QTextEdit>
#include <QTemporaryDir>
#include <QTimer>

#include <cstdio>

#ifdef Q_OS_WIN
#include <windows.h>
#include <io.h>
#endif

#include "editor/editorwidget.h"
#include "files/filemanager.h"
#include "ui/findreplacedialog.h"
#include "ui/mainwindow.h"
#include "validation/documentvalidator.h"

#ifdef Q_OS_WIN
// При запуске без консоли (например, из Проводника) приложение подсистемы WIN32
// не получает stdio; подключаем консоль родителя только в этом случае,
// чтобы перенаправленный вывод из оболочки не терялся.
static void attachParentConsole()
{
    if (_isatty(_fileno(stdout)))
        return;

    const HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    if (out != nullptr && out != INVALID_HANDLE_VALUE)
        return;

    if (AttachConsole(ATTACH_PARENT_PROCESS)) {
        freopen("CONOUT$", "w", stdout);
        freopen("CONOUT$", "w", stderr);
    }
}
#endif

namespace {

bool writeBytes(const QString &path, const QByteArray &data)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    if (file.write(data) != data.size()) {
        file.cancelWriting();
        return false;
    }
    return file.commit();
}

QByteArray readBytes(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return QByteArray();
    const QByteArray data = file.readAll();
    file.close();
    return data;
}

int runSelfTest()
{
    int failures = 0;
    const auto check = [&failures](bool ok, const QString &name) {
        printf("%s  %s\n", ok ? "[ ok ]" : "[FAIL]", name.toUtf8().constData());
        if (!ok)
            ++failures;
    };

    QTemporaryDir dir;
    if (!dir.isValid()) {
        printf("[FAIL]  could not create a temporary directory\n");
        return 1;
    }

    const QString txtPath = dir.filePath(QStringLiteral("roundtrip.txt"));
    const QString htmlPath = dir.filePath(QStringLiteral("roundtrip.html"));
    const QString missingPath = dir.filePath(QStringLiteral("no_such_file.txt"));
    const QString binaryPath = dir.filePath(QStringLiteral("binary.bin"));
    const QString corruptedPath = dir.filePath(QStringLiteral("corrupted.txt"));

    FileManager fileManager;
    DocumentValidator validator;
    QString errorMessage;

    {
        QTextEdit source;
        source.setPlainText(QString::fromUtf8("Привет, мир!\nВторая строка — проверка."));
        check(fileManager.save(txtPath, &source, &errorMessage), QStringLiteral("txt: сохранение файла"));
        check(readBytes(txtPath).contains("\r\n"), QStringLiteral("txt: CRLF-переносы строк"));

        QTextEdit reopened;
        check(fileManager.open(txtPath, &reopened, &errorMessage), QStringLiteral("txt: открытие файла"));
        check(reopened.toPlainText() == source.toPlainText(),
              QStringLiteral("txt: содержание сохранено после roundtrip"));
    }

    {
        QTextEdit source;
        source.setHtml(QStringLiteral(
            "<html><body><p style=\"font-weight:700;\">Полужирный заголовок</p>"
            "<p>Обычный текст</p></body></html>"));
        check(fileManager.save(htmlPath, &source, &errorMessage), QStringLiteral("html: сохранение файла"));

        const QByteArray raw = readBytes(htmlPath);
        check(QString::fromUtf8(raw).contains(QString::fromUtf8("Полужирный заголовок")),
              QStringLiteral("html: кириллица в файле"));
        check(raw.contains("font-weight"), QStringLiteral("html: форматирование в файле"));

        QTextEdit reopened;
        check(fileManager.open(htmlPath, &reopened, &errorMessage), QStringLiteral("html: открытие файла"));
        check(reopened.toPlainText() == source.toPlainText(),
              QStringLiteral("html: содержание сохранено после roundtrip"));
        check(reopened.toHtml().contains("font-weight"),
              QStringLiteral("html: полужирный стиль сохранён после roundtrip"));
    }

    {
        const DocumentValidator::Result result = validator.validateFile(missingPath);
        check(result.status == DocumentValidator::Status::NotFound,
              QStringLiteral("валидатор: несуществующий файл распознан"));

        QTextEdit editor;
        check(!fileManager.open(missingPath, &editor, &errorMessage),
              QStringLiteral("менеджер: открытие несуществующего файла отклонено"));
        check(!errorMessage.isEmpty(), QStringLiteral("менеджер: ошибка открытия на русском"));
    }

    {
        check(writeBytes(binaryPath, QByteArray("\x00\x01\x02binary\x00data", 13)),
              QStringLiteral("подготовка: бинарный файл создан"));
        const DocumentValidator::Result result = validator.validateFile(binaryPath);
        check(result.status == DocumentValidator::Status::Binary,
              QStringLiteral("валидатор: бинарный файл распознан"));
    }

    {
        check(writeBytes(corruptedPath, QByteArray("\xC3\x28 invalid utf8", 15)),
              QStringLiteral("подготовка: повреждённый файл создан"));
        const DocumentValidator::Result result = validator.validateFile(corruptedPath);
        check(result.status == DocumentValidator::Status::Corrupted,
              QStringLiteral("валидатор: невалидный UTF-8 распознан"));
    }

    {
        QTextEdit editor;
        editor.setPlainText(QString::fromUtf8("Привет мир\nмир правит миром"));
        FindReplaceDialog dialog(&editor);

        auto *findEdit = dialog.findChild<QLineEdit *>(QStringLiteral("findEdit"));
        auto *replaceEdit = dialog.findChild<QLineEdit *>(QStringLiteral("replaceEdit"));
        auto *caseCheck = dialog.findChild<QCheckBox *>(QStringLiteral("caseCheck"));
        auto *statusLabel = dialog.findChild<QLabel *>(QStringLiteral("statusLabel"));
        auto *findNextButton = dialog.findChild<QPushButton *>(QStringLiteral("findNextButton"));
        auto *replaceAllButton = dialog.findChild<QPushButton *>(QStringLiteral("replaceAllButton"));

        findEdit->setText(QString::fromUtf8("мир"));
        findNextButton->click();
        check(editor.textCursor().selectedText() == QString::fromUtf8("мир"),
              QStringLiteral("поиск: первое вхождение выделено"));
        findNextButton->click();
        check(editor.textCursor().selectedText() == QString::fromUtf8("мир"),
              QStringLiteral("поиск: следующее вхождение найдено"));

        replaceEdit->setText(QString::fromUtf8("Мир"));
        replaceAllButton->click();
        check(editor.toPlainText() == QString::fromUtf8("Привет Мир\nМир правит Миром"),
              QStringLiteral("замена: все вхождения заменены"));
        check(statusLabel->text().contains(QLatin1Char('3')),
              QStringLiteral("замена: показано количество замен"));

        caseCheck->setChecked(true);
        findEdit->setText(QString::fromUtf8("мир"));
        findNextButton->click();
        check(statusLabel->text() == QString::fromUtf8("Не найдено"),
              QStringLiteral("поиск: регистр учитывается, «Не найдено» показано"));
    }

    // --- v1.1: экспорт в PDF через FileManager ---
    {
        QTextEdit source;
        source.setPlainText(QString::fromUtf8("Экспорт в PDF — проверка FileManager."));

        const QString pdfPath = dir.filePath(QStringLiteral("export_no_ext"));
        QString pdfError;
        const QString targetPath = fileManager.exportPdf(source.document(), pdfPath, &pdfError);
        check(!targetPath.isEmpty() && targetPath.endsWith(QStringLiteral(".pdf"), Qt::CaseInsensitive),
              QStringLiteral("pdf: расширение .pdf добавлено автоматически"));

        const QByteArray pdfBytes = readBytes(targetPath);
        check(pdfBytes.left(5) == QByteArray("%PDF-"),
              QStringLiteral("pdf: файл начинается с заголовка %PDF"));
        int pageCount = 0;
        int pos = 0;
        while ((pos = pdfBytes.indexOf("/Type /Page", pos)) != -1) {
            const int next = pos + sizeof("/Type /Page") - 1;
            if (next >= pdfBytes.size() || pdfBytes.at(next) != 's')
                ++pageCount;
            pos = next;
        }
        check(pageCount == 1, QStringLiteral("pdf: документ содержит одну страницу"));
    }

    // --- v1.1: тёмная тема на стиле Fusion и возврат к родному стилю ---
    {
        // Действие ищем по подписи; при отсутствии блока темы не выполняем —
        // безусловный trigger() по нулевому указателю привёл бы к SIGSEGV.
        QSettings settings;
        const bool savedDark = settings.value(QStringLiteral("view/darkTheme"), false).toBool();
        const QString initialStyle = QApplication::style()->objectName();

        MainWindow window;

        QAction *themeAction = nullptr;
        for (QAction *action : window.findChildren<QAction *>()) {
            if (action->text() == QStringLiteral("Тёмная тема")) {
                themeAction = action;
                break;
            }
        }
        check(themeAction != nullptr, QStringLiteral("тема: действие «Тёмная тема» найдено"));

        if (themeAction) {
            if (themeAction->isChecked())
                themeAction->trigger(); // нормализация в светлое состояние

            themeAction->trigger(); // -> тёмная тема
            check(QApplication::style()->objectName() == QLatin1String("fusion"),
                  QStringLiteral("тема: тёмная тема включает стиль Fusion"));
            check(QApplication::palette().window().color() == QColor(53, 53, 53),
                  QStringLiteral("тема: палитра Window = 53/53/53"));

            themeAction->trigger(); // -> светлая тема
            check(QApplication::style()->objectName() == initialStyle,
                  QStringLiteral("тема: светлый режим восстанавливает исходный стиль"));
            check(QApplication::palette().window().color() != QColor(53, 53, 53),
                  QStringLiteral("тема: тёмная палитра снята"));

            if (themeAction->isChecked() != savedDark)
                themeAction->trigger();
        }
        settings.setValue(QStringLiteral("view/darkTheme"), savedDark);
        settings.sync();
    }

    // --- v1.1: горячие клавиши зума Ctrl+, Ctrl+-, Ctrl+0 ---
    {
        MainWindow window;
        EditorWidget *editor = window.findChild<EditorWidget *>();
        check(editor != nullptr, QStringLiteral("зум: редактор найден"));

        auto findAction = [&window](const QString &text) -> QAction * {
            for (QAction *action : window.findChildren<QAction *>()) {
                // Подпись хоткея отделена табуляцией — сравниваем только название.
                if (action->text().section(QLatin1Char('\t'), 0, 0) == text)
                    return action;
            }
            return nullptr;
        };

        QAction *zoomIn = findAction(QStringLiteral("Увеличить"));
        QAction *zoomOut = findAction(QStringLiteral("Уменьшить"));
        QAction *zoomReset = findAction(QStringLiteral("Сбросить масштаб"));
        check(zoomIn && zoomOut && zoomReset, QStringLiteral("зум: действия найдены"));

        // Подписи содержат «\t» перед хоткеем: в меню Qt не добавляет вторую подпись.
        check(zoomIn->text() == QStringLiteral("Увеличить\tCtrl+")
                  && zoomOut->text() == QStringLiteral("Уменьшить\tCtrl-")
                  && zoomReset->text() == QStringLiteral("Сбросить масштаб\tCtrl+0"),
              QStringLiteral("хоткеи: подписи Ctrl+ / Ctrl- / Ctrl+0"));
        check(zoomIn->shortcuts().size() == 1
                  && zoomIn->shortcuts().at(0) == QKeySequence(Qt::CTRL | Qt::Key_Plus),
              QStringLiteral("хоткеи: «Увеличить» = Ctrl+ (Ctrl+Plus)"));
        check(zoomOut->shortcuts().size() == 1
                  && zoomOut->shortcuts().at(0) == QKeySequence(Qt::CTRL | Qt::Key_Minus),
              QStringLiteral("хоткеи: «Уменьшить» = Ctrl+-"));
        printf("      menu hints: zoomIn=%s zoomOut=%s zoomReset=%s\n",
               qUtf8Printable(zoomIn->shortcut().toString(QKeySequence::NativeText)),
               qUtf8Printable(zoomOut->shortcut().toString(QKeySequence::NativeText)),
               qUtf8Printable(zoomReset->shortcut().toString(QKeySequence::NativeText)));
        check(zoomReset->shortcuts().size() == 1
                  && zoomReset->shortcuts().at(0) == QKeySequence(Qt::CTRL | Qt::Key_0),
              QStringLiteral("хоткеи: «Сбросить масштаб» = Ctrl+0"));

        check(editor->zoomPercent() == 100, QStringLiteral("зум: стартовый масштаб 100%"));
        zoomIn->trigger();
        check(editor->zoomPercent() == 110, QStringLiteral("зум: увеличение до 110%"));
        zoomOut->trigger();
        zoomOut->trigger();
        check(editor->zoomPercent() == 90, QStringLiteral("зум: уменьшение до 90%"));
        zoomReset->trigger();
        check(editor->zoomPercent() == 100, QStringLiteral("зум: сброс до 100%"));
    }

    printf(failures == 0 ? "SELF-TEST PASSED\n" : "SELF-TEST FAILED (%d)\n", failures);
    return failures == 0 ? 0 : 1;
}

int runScreenshot(const QString &path, bool dark)
{
    MainWindow window;
    window.resize(1024, 768);

    if (auto *editor = window.findChild<QTextEdit *>()) {
        editor->setHtml(QStringLiteral(
            "<html><body>"
            "<p style=\"font-weight:700;\">Пример выделенного текста</p>"
            "<p>Обычный текст для проверки интерфейса и панелей.</p>"
            "</body></html>"));
        editor->document()->setModified(false);
    }

    // Принудительно приводим тему к запрошенному состоянию (независимо от
    // сохранённой настройки view/darkTheme) и запоминаем исходное значение,
    // чтобы восстановить его после съёмки.
    QSettings settings;
    const bool savedDark = settings.value(QStringLiteral("view/darkTheme"), false).toBool();
    for (QAction *action : window.findChildren<QAction *>()) {
        if (action->text() == QStringLiteral("Тёмная тема")) {
            if (action->isChecked() != dark)
                action->trigger();
            break;
        }
    }

    window.show();

    QTimer::singleShot(400, [&window, path, savedDark]() {
        const QPixmap image = window.grab();
        const bool saved = image.save(path);

        QSettings restore;
        restore.setValue(QStringLiteral("view/darkTheme"), savedDark);
        restore.sync();

        printf(saved ? "SCREENSHOT SAVED: %s\n" : "SCREENSHOT FAILED: %s\n",
               qUtf8Printable(path));
        QApplication::exit(saved ? 0 : 1);
    });

    return QApplication::exec();
}

}

int main(int argc, char *argv[])
{
#ifdef Q_OS_WIN
    attachParentConsole();
#endif

    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("TextEditor"));
    QApplication::setOrganizationName(QStringLiteral("TextEditorMVP"));

    const QStringList args = QApplication::arguments();

    if (args.contains(QStringLiteral("--self-test")))
        return runSelfTest();

    const int screenshotIndex = args.indexOf(QStringLiteral("--screenshot"));
    if (screenshotIndex >= 0) {
        if (screenshotIndex + 1 >= args.size()) {
            printf("usage: text_editor --screenshot <path.png> [--dark]\n");
            return 2;
        }
        return runScreenshot(args.at(screenshotIndex + 1),
                             args.contains(QStringLiteral("--dark")));
    }

    MainWindow window;
    window.show();

    return app.exec();
}
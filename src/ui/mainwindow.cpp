#include "ui/mainwindow.h"

#include <QActionGroup>
#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QFileDialog>
#include <QGuiApplication>
#include <QFileInfo>
#include <QFontComboBox>
#include <QKeySequence>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPalette>
#include <QSettings>
#include <QSpinBox>
#include <QStatusBar>
#include <QStyleFactory>
#include <QTextDocument>
#include <QToolBar>

#include <algorithm>

#include "editor/editorwidget.h"
#include "formatting/formatcontroller.h"
#include "ui/findreplacedialog.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    resize(1024, 768);

    // Стиль запоминается до применения темы, чтобы светлая тема вернула его обратно.
    m_defaultStyleName = QApplication::style()->objectName();

    m_editor = new EditorWidget(this);
    setCentralWidget(m_editor);

    createActions();
    createMenus();
    createToolbars();
    createStatusBar();

    connect(m_newAction, &QAction::triggered, this, &MainWindow::onNew);
    connect(m_openAction, &QAction::triggered, this, &MainWindow::onOpen);
    connect(m_saveAction, &QAction::triggered, this, &MainWindow::onSave);
    connect(m_saveAsAction, &QAction::triggered, this, &MainWindow::onSaveAs);
    connect(m_exportPdfAction, &QAction::triggered, this, &MainWindow::onExportPdf);
    connect(m_exitAction, &QAction::triggered, this, &MainWindow::onExit);
    connect(m_findReplaceAction, &QAction::triggered, this, &MainWindow::onFindReplace);
    connect(m_editor->document(), &QTextDocument::modificationChanged,
            this, &MainWindow::onModificationChanged);
    connect(m_editor->document(), &QTextDocument::contentsChanged,
            this, &MainWindow::updateWordCount);
    connect(m_editor, &EditorWidget::zoomChanged,
            this, &MainWindow::onZoomChanged);

    connect(m_editor, &QTextEdit::cursorPositionChanged,
            this, &MainWindow::onCursorChanged);
    connect(m_editor, &QTextEdit::undoAvailable, m_undoAction, &QAction::setEnabled);
    connect(m_editor, &QTextEdit::redoAvailable, m_redoAction, &QAction::setEnabled);
    connect(m_editor, &QTextEdit::copyAvailable, m_cutAction, &QAction::setEnabled);
    connect(m_editor, &QTextEdit::copyAvailable, m_copyAction, &QAction::setEnabled);

    connect(m_undoAction, &QAction::triggered, m_editor, &QTextEdit::undo);
    connect(m_redoAction, &QAction::triggered, m_editor, &QTextEdit::redo);
    connect(m_cutAction, &QAction::triggered, m_editor, &QTextEdit::cut);
    connect(m_copyAction, &QAction::triggered, m_editor, &QTextEdit::copy);
    connect(m_pasteAction, &QAction::triggered, m_editor, &QTextEdit::paste);
    connect(m_selectAllAction, &QAction::triggered, m_editor, &QTextEdit::selectAll);

    connect(m_fontAction, &QAction::triggered, this, [this]() {
        m_fontCombo->setFocus();
        m_fontCombo->showPopup();
    });
    connect(m_sizeAction, &QAction::triggered, this, [this]() {
        m_sizeSpin->setFocus();
        m_sizeSpin->selectAll();
    });

    auto updatePasteState = [this]() {
        m_pasteAction->setEnabled(!QGuiApplication::clipboard()->text().isEmpty());
    };
    connect(QGuiApplication::clipboard(), &QClipboard::dataChanged, this, updatePasteState);
    updatePasteState();

    m_formatController = new FormatController(m_editor, m_boldAction, m_italicAction,
                                              m_underlineAction, m_fontCombo,
                                              m_sizeSpin, this);
    m_formatController->setAlignmentActions(m_alignLeftAction, m_alignCenterAction,
                                            m_alignRightAction, m_alignJustifyAction);
    m_formatController->setColorAction(m_textColorAction);

    connect(m_wordWrapAction, &QAction::toggled, m_editor, &EditorWidget::setWordWrapMode);
    connect(m_wordWrapAction, &QAction::toggled, this, [this](bool) {
        if (m_restoringSettings)
            return;
        QSettings settings;
        settings.setValue(QStringLiteral("view/wordWrap"), m_wordWrapAction->isChecked());
    });
    connect(m_themeAction, &QAction::toggled, this, &MainWindow::onThemeToggled);
    connect(m_zoomInAction, &QAction::triggered, m_editor, &EditorWidget::zoomIn);
    connect(m_zoomOutAction, &QAction::triggered, m_editor, &EditorWidget::zoomOut);
    connect(m_zoomResetAction, &QAction::triggered, m_editor, &EditorWidget::resetZoom);

    connect(m_recentFilesMenu, &QMenu::aboutToShow, this, [this]() {
        pruneRecentFiles();
        updateRecentFilesMenu();
    });
    connect(m_clearRecentAction, &QAction::triggered, this, &MainWindow::onClearRecentFiles);

    loadSettings();

    updateTitle();
    updateFormatLabel();
    onCursorChanged();
}

void MainWindow::createActions()
{
    m_newAction = new QAction(tr("Создать"), this);
    m_newAction->setShortcut(QKeySequence::New);

    m_openAction = new QAction(tr("Открыть"), this);
    m_openAction->setShortcut(QKeySequence::Open);

    m_saveAction = new QAction(tr("Сохранить"), this);
    m_saveAction->setShortcut(QKeySequence::Save);

    m_saveAsAction = new QAction(tr("Сохранить как"), this);
    m_saveAsAction->setShortcut(QKeySequence::SaveAs);

    m_exportPdfAction = new QAction(tr("Экспорт в PDF..."), this);

    m_exitAction = new QAction(tr("Выход"), this);

    m_clearRecentAction = new QAction(tr("Очистить список"), this);

    m_undoAction = new QAction(tr("Отменить"), this);
    m_undoAction->setShortcut(QKeySequence::Undo);
    m_undoAction->setEnabled(false);

    m_redoAction = new QAction(tr("Повторить"), this);
    // На Windows QKeySequence::Redo уже означает Ctrl+Y — явный дубликат не добавляем.
    {
        QList<QKeySequence> redoShortcuts{QKeySequence::Redo};
        const QKeySequence ctrlY(QStringLiteral("Ctrl+Y"));
        if (!redoShortcuts.contains(ctrlY))
            redoShortcuts.prepend(ctrlY);
        m_redoAction->setShortcuts(redoShortcuts);
    }
    m_redoAction->setEnabled(false);

    m_cutAction = new QAction(tr("Вырезать"), this);
    m_cutAction->setShortcut(QKeySequence::Cut);
    m_cutAction->setEnabled(false);

    m_copyAction = new QAction(tr("Копировать"), this);
    m_copyAction->setShortcut(QKeySequence::Copy);
    m_copyAction->setEnabled(false);

    m_pasteAction = new QAction(tr("Вставить"), this);
    m_pasteAction->setShortcut(QKeySequence::Paste);

    m_selectAllAction = new QAction(tr("Выделить всё"), this);
    m_selectAllAction->setShortcut(QKeySequence::SelectAll);

    m_findReplaceAction = new QAction(tr("Поиск и замена"), this);
    m_findReplaceAction->setShortcuts({QKeySequence("Ctrl+F"), QKeySequence("Ctrl+H")});

    m_fontAction = new QAction(tr("Шрифт"), this);
    m_sizeAction = new QAction(tr("Размер"), this);
    m_boldAction = new QAction(tr("Полужирный"), this);
    m_boldAction->setShortcut(QKeySequence::Bold);
    m_boldAction->setCheckable(true);
    m_italicAction = new QAction(tr("Курсив"), this);
    m_italicAction->setShortcut(QKeySequence::Italic);
    m_italicAction->setCheckable(true);
    m_underlineAction = new QAction(tr("Подчёркнутый"), this);
    m_underlineAction->setShortcut(QKeySequence::Underline);
    m_underlineAction->setCheckable(true);
    m_textColorAction = new QAction(tr("Цвет текста..."), this);

    m_alignLeftAction = new QAction(tr("По левому краю"), this);
    m_alignCenterAction = new QAction(tr("По центру"), this);
    m_alignRightAction = new QAction(tr("По правому краю"), this);
    m_alignJustifyAction = new QAction(tr("По ширине"), this);
    m_alignmentGroup = new QActionGroup(this);
    m_alignmentGroup->setExclusive(true);
    for (QAction *action : {m_alignLeftAction, m_alignCenterAction,
                            m_alignRightAction, m_alignJustifyAction}) {
        action->setCheckable(true);
        m_alignmentGroup->addAction(action);
    }
    m_alignLeftAction->setChecked(true);

    m_wordWrapAction = new QAction(tr("Перенос по словам"), this);
    m_wordWrapAction->setCheckable(true);
    m_wordWrapAction->setChecked(true);

    m_themeAction = new QAction(tr("Тёмная тема"), this);
    m_themeAction->setCheckable(true);

    // Подпись «Ctrl+» задаётся в тексте действия: Qt печатает Ctrl+Plus как «Ctrl++».
    m_zoomInAction = new QAction(tr("Увеличить\tCtrl+"), this);
    // Строка "Ctrl+" парсится Qt в пустую последовательность, поэтому комбинация
    // задаётся явно; Key_Plus также срабатывает на основном ряду (Ctrl+Shift+=).
    m_zoomInAction->setShortcuts({QKeySequence(Qt::CTRL | Qt::Key_Plus)});

    m_zoomOutAction = new QAction(tr("Уменьшить\tCtrl-"), this);
    m_zoomOutAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Minus));

    m_zoomResetAction = new QAction(tr("Сбросить масштаб\tCtrl+0"), this);
    m_zoomResetAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_0));
}

void MainWindow::createMenus()
{
    QMenu *fileMenu = menuBar()->addMenu(tr("Файл"));
    fileMenu->addAction(m_newAction);
    fileMenu->addAction(m_openAction);
    fileMenu->addAction(m_saveAction);
    fileMenu->addAction(m_saveAsAction);
    fileMenu->addAction(m_exportPdfAction);
    fileMenu->addSeparator();
    m_recentFilesMenu = fileMenu->addMenu(tr("Недавние файлы"));
    fileMenu->addAction(m_clearRecentAction);
    fileMenu->addSeparator();
    fileMenu->addAction(m_exitAction);

    QMenu *editMenu = menuBar()->addMenu(tr("Правка"));
    editMenu->addAction(m_undoAction);
    editMenu->addAction(m_redoAction);
    editMenu->addSeparator();
    editMenu->addAction(m_cutAction);
    editMenu->addAction(m_copyAction);
    editMenu->addAction(m_pasteAction);
    editMenu->addSeparator();
    editMenu->addAction(m_selectAllAction);
    editMenu->addSeparator();
    editMenu->addAction(m_findReplaceAction);

    QMenu *formatMenu = menuBar()->addMenu(tr("Формат"));
    formatMenu->addAction(m_fontAction);
    formatMenu->addAction(m_sizeAction);
    formatMenu->addSeparator();
    formatMenu->addAction(m_boldAction);
    formatMenu->addAction(m_italicAction);
    formatMenu->addAction(m_underlineAction);
    formatMenu->addAction(m_textColorAction);
    formatMenu->addSeparator();
    QMenu *alignMenu = formatMenu->addMenu(tr("Выравнивание"));
    alignMenu->addAction(m_alignLeftAction);
    alignMenu->addAction(m_alignCenterAction);
    alignMenu->addAction(m_alignRightAction);
    alignMenu->addAction(m_alignJustifyAction);

    QMenu *viewMenu = menuBar()->addMenu(tr("Вид"));
    viewMenu->addAction(m_wordWrapAction);
    viewMenu->addAction(m_themeAction);
    viewMenu->addSeparator();
    viewMenu->addAction(m_zoomInAction);
    viewMenu->addAction(m_zoomOutAction);
    viewMenu->addAction(m_zoomResetAction);
}

void MainWindow::createToolbars()
{
    QToolBar *mainToolBar = addToolBar(tr("Главная панель"));
    mainToolBar->setObjectName(QStringLiteral("mainToolBar"));
    mainToolBar->setMovable(false);
    mainToolBar->addAction(m_newAction);
    mainToolBar->addAction(m_openAction);
    mainToolBar->addAction(m_saveAction);
    mainToolBar->addSeparator();
    mainToolBar->addAction(m_undoAction);
    mainToolBar->addAction(m_redoAction);
    mainToolBar->addSeparator();
    mainToolBar->addAction(m_cutAction);
    mainToolBar->addAction(m_copyAction);
    mainToolBar->addAction(m_pasteAction);
    mainToolBar->addSeparator();
    mainToolBar->addAction(m_findReplaceAction);

    addToolBarBreak();

    QToolBar *formatToolBar = addToolBar(tr("Панель форматирования"));
    formatToolBar->setObjectName(QStringLiteral("formatToolBar"));
    formatToolBar->setMovable(false);

    m_fontCombo = new QFontComboBox(formatToolBar);
    m_fontCombo->setCurrentFont(m_editor->font());
    m_fontCombo->setToolTip(tr("Шрифт"));
    formatToolBar->addWidget(m_fontCombo);

    m_sizeSpin = new QSpinBox(formatToolBar);
    m_sizeSpin->setRange(6, 96);
    m_sizeSpin->setValue(m_editor->font().pointSize());
    m_sizeSpin->setSuffix(tr(" пт"));
    m_sizeSpin->setToolTip(tr("Размер шрифта"));
    formatToolBar->addWidget(m_sizeSpin);

    formatToolBar->addSeparator();
    formatToolBar->addAction(m_boldAction);
    formatToolBar->addAction(m_italicAction);
    formatToolBar->addAction(m_underlineAction);
    formatToolBar->addSeparator();
    formatToolBar->addAction(m_textColorAction);
}

void MainWindow::createStatusBar()
{
    m_positionLabel = new QLabel(this);
    statusBar()->addWidget(m_positionLabel);

    m_wordCountLabel = new QLabel(this);
    statusBar()->addWidget(m_wordCountLabel);

    m_zoomLabel = new QLabel(this);
    statusBar()->addPermanentWidget(m_zoomLabel);

    m_formatLabel = new QLabel(tr("TXT, UTF-8"), this);
    statusBar()->addPermanentWidget(m_formatLabel);

    updateZoomLabel(m_editor->zoomPercent());
    updateWordCount();
}

void MainWindow::onCursorChanged()
{
    m_positionLabel->setText(tr("Стр: %1, Стб: %2")
                                 .arg(m_editor->cursorLine())
                                 .arg(m_editor->cursorColumn()));
}

void MainWindow::updateWordCount()
{
    const QString text = m_editor->toPlainText();
    int words = 0;
    bool inWord = false;
    for (const QChar ch : text) {
        if (ch.isSpace()) {
            inWord = false;
        } else if (!inWord) {
            ++words;
            inWord = true;
        }
    }
    m_wordCountLabel->setText(tr("Слов: %1, Символов: %2").arg(words).arg(text.length()));
}

void MainWindow::onZoomChanged(int percent)
{
    updateZoomLabel(percent);
}

void MainWindow::updateZoomLabel(int percent)
{
    m_zoomLabel->setText(tr("Масштаб: %1%").arg(percent));
}

bool MainWindow::confirmUnsavedChanges()
{
    if (!m_editor->document()->isModified())
        return true;

    switch (DocumentValidator::promptUnsavedChanges(this)) {
    case DocumentValidator::PromptChoice::Save:
        if (m_currentPath.isEmpty())
            onSaveAs();
        else
            onSave();
        return !m_editor->document()->isModified();
    case DocumentValidator::PromptChoice::Discard:
        return true;
    case DocumentValidator::PromptChoice::Cancel:
    default:
        return false;
    }
}

void MainWindow::onNew()
{
    if (!confirmUnsavedChanges())
        return;
    m_fileManager.newDocument(m_editor);
    m_currentPath.clear();
    updateTitle();
    updateFormatLabel();
}

void MainWindow::onOpen()
{
    if (!confirmUnsavedChanges())
        return;

    const QString path = QFileDialog::getOpenFileName(this, tr("Открыть файл"),
                                                      QString(), FileManager::fileFilter());
    if (path.isEmpty())
        return;

    openFile(path);
}

void MainWindow::openFile(const QString &path)
{
    const DocumentValidator::Result validation = m_validator.validateFile(path);
    if (validation.status != DocumentValidator::Status::Ok) {
        QMessageBox::warning(this, tr("Ошибка открытия файла"),
                             DocumentValidator::statusMessage(validation));
        return;
    }

    QString errorMessage;
    if (!m_fileManager.open(path, m_editor, &errorMessage)) {
        QMessageBox::critical(this, tr("Ошибка открытия файла"), errorMessage);
        return;
    }

    m_currentPath = path;
    addRecentFile(path);
    updateTitle();
    updateFormatLabel();
}

void MainWindow::onSave()
{
    if (m_currentPath.isEmpty()) {
        onSaveAs();
        return;
    }

    QString errorMessage;
    if (!m_fileManager.save(m_currentPath, m_editor, &errorMessage)) {
        QMessageBox::critical(this, tr("Ошибка сохранения файла"), errorMessage);
        return;
    }
    updateTitle();
}

void MainWindow::onSaveAs()
{
    const QString path = QFileDialog::getSaveFileName(this, tr("Сохранить файл как"),
                                                      m_currentPath, FileManager::fileFilter());
    if (path.isEmpty())
        return;

    QString errorMessage;
    if (!m_fileManager.save(path, m_editor, &errorMessage)) {
        QMessageBox::critical(this, tr("Ошибка сохранения файла"), errorMessage);
        return;
    }

    m_currentPath = path;
    addRecentFile(path);
    updateTitle();
    updateFormatLabel();
}

void MainWindow::onExportPdf()
{
    const QString path = QFileDialog::getSaveFileName(this, tr("Экспорт в PDF"),
                                                      m_currentPath, tr("Документ PDF (*.pdf)"));
    if (path.isEmpty())
        return;

    QString errorMessage;
    const QString targetPath = m_fileManager.exportPdf(m_editor->document(), path, &errorMessage);
    if (targetPath.isEmpty()) {
        QMessageBox::critical(this, tr("Ошибка экспорта в PDF"), errorMessage);
        return;
    }

    QMessageBox::information(this, tr("Экспорт в PDF"),
                             tr("Документ экспортирован в PDF:\n%1").arg(targetPath));
}

void MainWindow::onExit()
{
    close();
}

void MainWindow::onFindReplace()
{
    if (!m_findReplaceDialog)
        m_findReplaceDialog = new FindReplaceDialog(m_editor, this);

    m_findReplaceDialog->setFindTextFromSelection();
    m_findReplaceDialog->show();
    m_findReplaceDialog->raise();
    m_findReplaceDialog->activateWindow();
}

void MainWindow::onThemeToggled(bool dark)
{
    m_darkTheme = dark;
    applyTheme(dark);

    if (m_restoringSettings)
        return;
    QSettings settings;
    settings.setValue(QStringLiteral("view/darkTheme"), dark);
}

void MainWindow::applyTheme(bool dark)
{
    // Тёмная тема использует стиль Fusion: он целиком опирается на палитру,
    // поэтому меню, всплывающие списки и скроллбары тоже темнеют (родной
    // стиль Windows игнорирует большую часть палитры).
    if (dark) {
        if (QApplication::style()->objectName() != QLatin1String("fusion")) {
            if (auto *fusionStyle = QStyleFactory::create(QStringLiteral("Fusion")))
                QApplication::setStyle(fusionStyle);
        }
    } else if (!m_defaultStyleName.isEmpty()
               && QApplication::style()->objectName() != m_defaultStyleName) {
        if (auto *defaultStyle = QStyleFactory::create(m_defaultStyleName))
            QApplication::setStyle(defaultStyle);
    }

    QPalette palette;
    if (dark) {
        palette.setColor(QPalette::Window, QColor(53, 53, 53));
        palette.setColor(QPalette::WindowText, Qt::white);
        palette.setColor(QPalette::Base, QColor(35, 35, 35));
        palette.setColor(QPalette::AlternateBase, QColor(53, 53, 53));
        palette.setColor(QPalette::ToolTipBase, QColor(53, 53, 53));
        palette.setColor(QPalette::ToolTipText, Qt::white);
        palette.setColor(QPalette::Text, Qt::white);
        palette.setColor(QPalette::Button, QColor(53, 53, 53));
        palette.setColor(QPalette::ButtonText, Qt::white);
        palette.setColor(QPalette::BrightText, Qt::red);
        palette.setColor(QPalette::Link, QColor(42, 130, 218));
        palette.setColor(QPalette::Highlight, QColor(42, 130, 218));
        palette.setColor(QPalette::HighlightedText, Qt::white);
        palette.setColor(QPalette::PlaceholderText, QColor(128, 128, 128));
        palette.setColor(QPalette::Disabled, QPalette::WindowText, QColor(128, 128, 128));
        palette.setColor(QPalette::Disabled, QPalette::Text, QColor(128, 128, 128));
        palette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(128, 128, 128));
    } else {
        palette = style()->standardPalette();
    }
    QApplication::setPalette(palette);
}

void MainWindow::loadSettings()
{
    QSettings settings;
    m_restoringSettings = true;

    const QByteArray geometry = settings.value(QStringLiteral("window/geometry")).toByteArray();
    if (!geometry.isEmpty())
        restoreGeometry(geometry);

    m_wordWrapAction->setChecked(settings.value(QStringLiteral("view/wordWrap"), true).toBool());
    m_themeAction->setChecked(settings.value(QStringLiteral("view/darkTheme"), false).toBool());
    m_recentFiles = settings.value(QStringLiteral("files/recentFiles")).toStringList();

    m_restoringSettings = false;

    pruneRecentFiles();
    updateRecentFilesMenu();
}

void MainWindow::saveSettings()
{
    QSettings settings;
    settings.setValue(QStringLiteral("window/geometry"), saveGeometry());
    settings.setValue(QStringLiteral("view/wordWrap"), m_wordWrapAction->isChecked());
    settings.setValue(QStringLiteral("view/darkTheme"), m_darkTheme);
    settings.setValue(QStringLiteral("files/recentFiles"), m_recentFiles);
}

void MainWindow::addRecentFile(const QString &path)
{
    m_recentFiles.removeAll(path);
    m_recentFiles.prepend(path);
    while (m_recentFiles.size() > kMaxRecentFiles)
        m_recentFiles.removeLast();

    updateRecentFilesMenu();

    if (m_restoringSettings)
        return;
    saveSettings();
}

void MainWindow::pruneRecentFiles()
{
    m_recentFiles.erase(std::remove_if(m_recentFiles.begin(), m_recentFiles.end(),
                                       [](const QString &path) {
                                           return !QFileInfo(path).isFile();
                                       }),
                        m_recentFiles.end());
}

void MainWindow::updateRecentFilesMenu()
{
    m_recentFilesMenu->clear();

    if (m_recentFiles.isEmpty()) {
        QAction *emptyAction = m_recentFilesMenu->addAction(tr("Список пуст"));
        emptyAction->setEnabled(false);
        m_clearRecentAction->setEnabled(false);
        return;
    }

    m_clearRecentAction->setEnabled(true);
    for (const QString &path : m_recentFiles) {
        QAction *action = m_recentFilesMenu->addAction(QFileInfo(path).fileName());
        action->setToolTip(path);
        action->setData(path);
        connect(action, &QAction::triggered, this, &MainWindow::onOpenRecent);
    }
}

void MainWindow::onOpenRecent()
{
    QAction *action = qobject_cast<QAction *>(sender());
    if (!action)
        return;

    if (!confirmUnsavedChanges())
        return;

    openFile(action->data().toString());
}

void MainWindow::onClearRecentFiles()
{
    m_recentFiles.clear();
    updateRecentFilesMenu();

    if (m_restoringSettings)
        return;
    QSettings settings;
    settings.setValue(QStringLiteral("files/recentFiles"), m_recentFiles);
}

void MainWindow::onModificationChanged(bool)
{
    updateTitle();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (confirmUnsavedChanges()) {
        saveSettings();
        event->accept();
    } else {
        event->ignore();
    }
}

void MainWindow::updateTitle()
{
    QString title = tr("Продвинутый текстовый редактор");
    if (!m_currentPath.isEmpty())
        title += QStringLiteral(" — %1").arg(QFileInfo(m_currentPath).fileName());
    if (m_editor->document()->isModified())
        title += QStringLiteral(" *");
    setWindowTitle(title);
}

void MainWindow::updateFormatLabel()
{
    const FileManager::Format format =
        m_currentPath.isEmpty() ? FileManager::Format::PlainText
                                : FileManager::formatForPath(m_currentPath);
    m_formatLabel->setText(QStringLiteral("%1, UTF-8")
                               .arg(FileManager::formatDisplayName(format)));
}
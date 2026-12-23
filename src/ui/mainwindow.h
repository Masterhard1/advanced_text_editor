#pragma once

#include <QMainWindow>
#include <QString>
#include <QStringList>

#include "files/filemanager.h"
#include "validation/documentvalidator.h"

class QAction;
class QActionGroup;
class QFontComboBox;
class QSpinBox;
class QLabel;
class QMenu;
class EditorWidget;
class FindReplaceDialog;
class FormatController;
class QCloseEvent;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onCursorChanged();
    void onNew();
    void onOpen();
    void onSave();
    void onSaveAs();
    void onExit();
    void onFindReplace();
    void onModificationChanged(bool modified);
    void onZoomChanged(int percent);
    void updateWordCount();
    void onExportPdf();
    void onOpenRecent();
    void onClearRecentFiles();
    void onThemeToggled(bool dark);

private:
    void createActions();
    void createMenus();
    void createToolbars();
    void createStatusBar();

    bool confirmUnsavedChanges();
    void updateTitle();
    void updateFormatLabel();
    void updateZoomLabel(int percent);

    void loadSettings();
    void saveSettings();
    void addRecentFile(const QString &path);
    void pruneRecentFiles();
    void updateRecentFilesMenu();
    void openFile(const QString &path);
    void applyTheme(bool dark);

    EditorWidget *m_editor = nullptr;
    FindReplaceDialog *m_findReplaceDialog = nullptr;
    FormatController *m_formatController = nullptr;

    QFontComboBox *m_fontCombo = nullptr;
    QSpinBox *m_sizeSpin = nullptr;

    QLabel *m_positionLabel = nullptr;
    QLabel *m_wordCountLabel = nullptr;
    QLabel *m_zoomLabel = nullptr;
    QLabel *m_formatLabel = nullptr;

    FileManager m_fileManager;
    DocumentValidator m_validator;
    QString m_currentPath;

    static constexpr int kMaxRecentFiles = 8;
    QStringList m_recentFiles;
    bool m_darkTheme = false;
    bool m_restoringSettings = false;
    QString m_defaultStyleName;

    // Файл
    QAction *m_newAction = nullptr;
    QAction *m_openAction = nullptr;
    QAction *m_saveAction = nullptr;
    QAction *m_saveAsAction = nullptr;
    QAction *m_exportPdfAction = nullptr;
    QAction *m_exitAction = nullptr;
    QMenu *m_recentFilesMenu = nullptr;
    QAction *m_clearRecentAction = nullptr;
    // Правка
    QAction *m_undoAction = nullptr;
    QAction *m_redoAction = nullptr;
    QAction *m_cutAction = nullptr;
    QAction *m_copyAction = nullptr;
    QAction *m_pasteAction = nullptr;
    QAction *m_selectAllAction = nullptr;
    QAction *m_findReplaceAction = nullptr;
    // Формат
    QAction *m_fontAction = nullptr;
    QAction *m_sizeAction = nullptr;
    QAction *m_boldAction = nullptr;
    QAction *m_italicAction = nullptr;
    QAction *m_underlineAction = nullptr;
    QAction *m_textColorAction = nullptr;
    QAction *m_alignLeftAction = nullptr;
    QAction *m_alignCenterAction = nullptr;
    QAction *m_alignRightAction = nullptr;
    QAction *m_alignJustifyAction = nullptr;
    QActionGroup *m_alignmentGroup = nullptr;
    // Вид
    QAction *m_wordWrapAction = nullptr;
    QAction *m_themeAction = nullptr;
    QAction *m_zoomInAction = nullptr;
    QAction *m_zoomOutAction = nullptr;
    QAction *m_zoomResetAction = nullptr;
};
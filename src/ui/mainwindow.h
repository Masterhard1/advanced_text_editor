#pragma once

#include <QMainWindow>
#include <QString>

#include "files/filemanager.h"
#include "validation/documentvalidator.h"

class QAction;
class QActionGroup;
class QFontComboBox;
class QSpinBox;
class QLabel;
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

private:
    void createActions();
    void createMenus();
    void createToolbars();
    void createStatusBar();

    bool confirmUnsavedChanges();
    void updateTitle();
    void updateFormatLabel();

    EditorWidget *m_editor = nullptr;
    FindReplaceDialog *m_findReplaceDialog = nullptr;
    FormatController *m_formatController = nullptr;

    QFontComboBox *m_fontCombo = nullptr;
    QSpinBox *m_sizeSpin = nullptr;

    QLabel *m_positionLabel = nullptr;
    QLabel *m_formatLabel = nullptr;

    FileManager m_fileManager;
    DocumentValidator m_validator;
    QString m_currentPath;

    // File
    QAction *m_newAction = nullptr;
    QAction *m_openAction = nullptr;
    QAction *m_saveAction = nullptr;
    QAction *m_saveAsAction = nullptr;
    QAction *m_exitAction = nullptr;
    // Edit
    QAction *m_undoAction = nullptr;
    QAction *m_redoAction = nullptr;
    QAction *m_cutAction = nullptr;
    QAction *m_copyAction = nullptr;
    QAction *m_pasteAction = nullptr;
    QAction *m_selectAllAction = nullptr;
    QAction *m_findReplaceAction = nullptr;
    // Format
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
    // View
    QAction *m_wordWrapAction = nullptr;
    QAction *m_zoomInAction = nullptr;
    QAction *m_zoomOutAction = nullptr;
    QAction *m_zoomResetAction = nullptr;
};
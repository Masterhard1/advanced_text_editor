#pragma once

#include <QColor>
#include <QObject>

class QAction;
class QFontComboBox;
class QSpinBox;
class QTextCharFormat;
class QTextDocument;
class QTextEdit;

class FormatController : public QObject
{
    Q_OBJECT
public:
    FormatController(QTextEdit *editor,
                     QAction *bold, QAction *italic, QAction *underline,
                     QFontComboBox *fontCombo, QSpinBox *sizeSpin,
                     QObject *parent = nullptr);

    void setAlignmentActions(QAction *left, QAction *center,
                             QAction *right, QAction *justify);
    void setColorAction(QAction *action);

private slots:
    void onBoldToggled(bool checked);
    void onItalicToggled(bool checked);
    void onUnderlineToggled(bool checked);
    void onFontFamilyChanged(const QFont &newFont);
    void onFontSizeChanged(int pointSize);
    void chooseTextColor();
    void setAlignmentLeft();
    void setAlignmentCenter();
    void setAlignmentRight();
    void setAlignmentJustify();
    void syncWithDocument();

private:
    void applyCharFormat(const QTextCharFormat &format);

    QTextEdit *m_editor = nullptr;
    QAction *m_boldAction = nullptr;
    QAction *m_italicAction = nullptr;
    QAction *m_underlineAction = nullptr;
    QFontComboBox *m_fontCombo = nullptr;
    QSpinBox *m_sizeSpin = nullptr;
    QAction *m_alignLeftAction = nullptr;
    QAction *m_alignCenterAction = nullptr;
    QAction *m_alignRightAction = nullptr;
    QAction *m_alignJustifyAction = nullptr;

    QColor m_textColor = QColor(Qt::black);
    bool m_syncing = false;
};
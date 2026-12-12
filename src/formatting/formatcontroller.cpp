#include "formatting/formatcontroller.h"

#include <QAction>
#include <QColorDialog>
#include <QFont>
#include <QFontComboBox>
#include <QSpinBox>
#include <QTextBlockFormat>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>

namespace {

void applyBlockAlignment(QTextEdit *editor, Qt::Alignment alignment)
{
    QTextCursor cursor = editor->textCursor();
    QTextBlockFormat format;
    format.setAlignment(alignment);
    cursor.mergeBlockFormat(format);
    editor->setTextCursor(cursor);
}

}

FormatController::FormatController(QTextEdit *editor,
                                   QAction *bold, QAction *italic, QAction *underline,
                                   QFontComboBox *fontCombo, QSpinBox *sizeSpin,
                                   QObject *parent)
    : QObject(parent)
    , m_editor(editor)
    , m_boldAction(bold)
    , m_italicAction(italic)
    , m_underlineAction(underline)
    , m_fontCombo(fontCombo)
    , m_sizeSpin(sizeSpin)
{
    connect(m_boldAction, &QAction::toggled, this, &FormatController::onBoldToggled);
    connect(m_italicAction, &QAction::toggled, this, &FormatController::onItalicToggled);
    connect(m_underlineAction, &QAction::toggled, this, &FormatController::onUnderlineToggled);
    connect(m_fontCombo, &QFontComboBox::currentFontChanged,
            this, &FormatController::onFontFamilyChanged);
    connect(m_sizeSpin, &QSpinBox::valueChanged, this, &FormatController::onFontSizeChanged);

    connect(m_editor, &QTextEdit::cursorPositionChanged,
            this, &FormatController::syncWithDocument);
    connect(m_editor, &QTextEdit::currentCharFormatChanged,
            this, &FormatController::syncWithDocument);

    syncWithDocument();
}

void FormatController::setAlignmentActions(QAction *left, QAction *center,
                                           QAction *right, QAction *justify)
{
    m_alignLeftAction = left;
    m_alignCenterAction = center;
    m_alignRightAction = right;
    m_alignJustifyAction = justify;

    connect(left, &QAction::triggered, this, &FormatController::setAlignmentLeft);
    connect(center, &QAction::triggered, this, &FormatController::setAlignmentCenter);
    connect(right, &QAction::triggered, this, &FormatController::setAlignmentRight);
    connect(justify, &QAction::triggered, this, &FormatController::setAlignmentJustify);
}

void FormatController::setColorAction(QAction *action)
{
    connect(action, &QAction::triggered, this, &FormatController::chooseTextColor);
}

void FormatController::onBoldToggled(bool checked)
{
    if (m_syncing)
        return;

    QTextCharFormat format;
    format.setFontWeight(checked ? QFont::Bold : QFont::Normal);
    applyCharFormat(format);
}

void FormatController::onItalicToggled(bool checked)
{
    if (m_syncing)
        return;

    QTextCharFormat format;
    format.setFontItalic(checked);
    applyCharFormat(format);
}

void FormatController::onUnderlineToggled(bool checked)
{
    if (m_syncing)
        return;

    QTextCharFormat format;
    format.setFontUnderline(checked);
    applyCharFormat(format);
}

void FormatController::onFontFamilyChanged(const QFont &newFont)
{
    if (m_syncing)
        return;

    QTextCharFormat format;
    format.setFontFamilies({newFont.family()});
    applyCharFormat(format);
}

void FormatController::onFontSizeChanged(int pointSize)
{
    if (m_syncing)
        return;

    QTextCharFormat format;
    format.setFontPointSize(pointSize);
    applyCharFormat(format);
}

void FormatController::chooseTextColor()
{
    const QColor color = QColorDialog::getColor(m_textColor, m_editor,
                                                tr("Выбор цвета текста"));
    if (!color.isValid())
        return;

    m_textColor = color;
    QTextCharFormat format;
    format.setForeground(color);
    applyCharFormat(format);
}

void FormatController::setAlignmentLeft()
{
    applyBlockAlignment(m_editor, Qt::AlignLeft);
}

void FormatController::setAlignmentCenter()
{
    applyBlockAlignment(m_editor, Qt::AlignHCenter);
}

void FormatController::setAlignmentRight()
{
    applyBlockAlignment(m_editor, Qt::AlignRight);
}

void FormatController::setAlignmentJustify()
{
    applyBlockAlignment(m_editor, Qt::AlignJustify);
}

void FormatController::syncWithDocument()
{
    if (m_syncing)
        return;
    m_syncing = true;

    const QTextCharFormat format = m_editor->currentCharFormat();
    QFont syncedFont = format.font();
    if (syncedFont.pointSize() <= 0)
        syncedFont.setPointSize(m_editor->font().pointSize());
    if (!syncedFont.family().isEmpty())
        m_fontCombo->setCurrentFont(syncedFont);
    m_sizeSpin->setValue(syncedFont.pointSize());

    m_boldAction->setChecked(format.fontWeight() == QFont::Bold);
    m_italicAction->setChecked(format.fontItalic());
    m_underlineAction->setChecked(format.fontUnderline());

    const QColor foreground = format.foreground().color();
    if (foreground.isValid())
        m_textColor = foreground;

    if (m_alignLeftAction) {
        QTextCursor cursor = m_editor->textCursor();
        Qt::Alignment alignment = cursor.blockFormat().alignment();
        if (alignment == Qt::Alignment())
            alignment = Qt::AlignLeft;
        m_alignLeftAction->setChecked(alignment == Qt::AlignLeft);
        m_alignCenterAction->setChecked(alignment == Qt::AlignHCenter);
        m_alignRightAction->setChecked(alignment == Qt::AlignRight);
        m_alignJustifyAction->setChecked(alignment == Qt::AlignJustify);
    }

    m_syncing = false;
}

void FormatController::applyCharFormat(const QTextCharFormat &format)
{
    QTextCursor cursor = m_editor->textCursor();
    if (cursor.hasSelection()) {
        cursor.mergeCharFormat(format);
        m_editor->setTextCursor(cursor);
    } else {
        m_editor->mergeCurrentCharFormat(format);
    }
}
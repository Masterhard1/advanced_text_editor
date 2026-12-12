#include "editor/editorwidget.h"

#include <QFont>
#include <QTextBlock>
#include <QTextDocument>

EditorWidget::EditorWidget(QWidget *parent)
    : QTextEdit(parent)
{
    setAcceptRichText(true);
    setLineWrapMode(QTextEdit::WidgetWidth);
    applyDefaultFont();
}

int EditorWidget::cursorLine() const
{
    return document()->findBlock(textCursor().position()).blockNumber() + 1;
}

int EditorWidget::cursorColumn() const
{
    return textCursor().columnNumber() + 1;
}

void EditorWidget::setWordWrapMode(bool enabled)
{
    setLineWrapMode(enabled ? QTextEdit::WidgetWidth : QTextEdit::NoWrap);
}

void EditorWidget::zoomIn()
{
    changeFontSize(+1);
}

void EditorWidget::zoomOut()
{
    changeFontSize(-1);
}

void EditorWidget::resetZoom()
{
    setFontSize(kDefaultFontSize);
}

void EditorWidget::applyDefaultFont()
{
    setFontSize(kDefaultFontSize);
}

void EditorWidget::changeFontSize(int delta)
{
    setFontSize(font().pointSize() + delta);
}

void EditorWidget::setFontSize(int pointSize)
{
    pointSize = qBound(kMinFontSize, pointSize, kMaxFontSize);
    QFont newFont = font();
    newFont.setPointSize(pointSize);
    setFont(newFont);
    document()->setDefaultFont(newFont);
}
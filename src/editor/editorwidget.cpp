#include "editor/editorwidget.h"

#include <QFont>
#include <QTextBlock>
#include <QTextDocument>
#include <QWheelEvent>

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

int EditorWidget::zoomPercent() const
{
    return m_zoomPercent;
}

void EditorWidget::setWordWrapMode(bool enabled)
{
    setLineWrapMode(enabled ? QTextEdit::WidgetWidth : QTextEdit::NoWrap);
}

void EditorWidget::zoomIn()
{
    setZoomPercent(m_zoomPercent + kZoomStepPercent);
}

void EditorWidget::zoomOut()
{
    setZoomPercent(m_zoomPercent - kZoomStepPercent);
}

void EditorWidget::resetZoom()
{
    setZoomPercent(100);
}

void EditorWidget::setZoomPercent(int percent)
{
    percent = qBound(kMinZoomPercent, percent, kMaxZoomPercent);
    if (percent == m_zoomPercent)
        return;

    m_zoomPercent = percent;
    setFontSize(kDefaultFontSize * percent / 100);
    emit zoomChanged(m_zoomPercent);
}

void EditorWidget::wheelEvent(QWheelEvent *event)
{
    if (event->modifiers().testFlag(Qt::ControlModifier) && event->angleDelta().y() != 0) {
        if (event->angleDelta().y() > 0)
            zoomIn();
        else
            zoomOut();
        event->accept();
        return;
    }
    QTextEdit::wheelEvent(event);
}

void EditorWidget::applyDefaultFont()
{
    setFontSize(kDefaultFontSize);
}

void EditorWidget::setFontSize(int pointSize)
{
    pointSize = qBound(kMinFontSize, pointSize, kMaxFontSize);
    QFont newFont = font();
    newFont.setPointSize(pointSize);
    setFont(newFont);
    document()->setDefaultFont(newFont);
}
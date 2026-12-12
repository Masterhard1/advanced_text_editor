#pragma once

#include <QTextEdit>

class EditorWidget : public QTextEdit
{
    Q_OBJECT
public:
    explicit EditorWidget(QWidget *parent = nullptr);

    int cursorLine() const;
    int cursorColumn() const;

public slots:
    void setWordWrapMode(bool enabled);
    void zoomIn();
    void zoomOut();
    void resetZoom();

private:
    void applyDefaultFont();
    void changeFontSize(int delta);
    void setFontSize(int pointSize);

    static constexpr int kMinFontSize = 6;
    static constexpr int kMaxFontSize = 96;
    static constexpr int kDefaultFontSize = 12;
};
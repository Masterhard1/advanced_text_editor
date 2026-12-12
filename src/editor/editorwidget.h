#pragma once

#include <QTextEdit>

class QWheelEvent;

class EditorWidget : public QTextEdit
{
    Q_OBJECT
public:
    explicit EditorWidget(QWidget *parent = nullptr);

    int cursorLine() const;
    int cursorColumn() const;
    int zoomPercent() const;

public slots:
    void setWordWrapMode(bool enabled);
    void zoomIn();
    void zoomOut();
    void resetZoom();
    void setZoomPercent(int percent);

signals:
    void zoomChanged(int percent);

protected:
    void wheelEvent(QWheelEvent *event) override;

private:
    void applyDefaultFont();
    void setFontSize(int pointSize);

    int m_zoomPercent = 100;

    static constexpr int kMinZoomPercent = 50;
    static constexpr int kMaxZoomPercent = 300;
    static constexpr int kZoomStepPercent = 10;
    static constexpr int kMinFontSize = 6;
    static constexpr int kMaxFontSize = 96;
    static constexpr int kDefaultFontSize = 12;
};
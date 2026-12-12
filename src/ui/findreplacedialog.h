#pragma once

#include <QDialog>
#include <QTextDocument>

class QCheckBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTextEdit;

class FindReplaceDialog : public QDialog
{
    Q_OBJECT
public:
    explicit FindReplaceDialog(QTextEdit *editor, QWidget *parent = nullptr);

    void setFindTextFromSelection();

private slots:
    void findNext();
    void replaceCurrent();
    void replaceAll();

private:
    QTextDocument::FindFlags findFlags() const;
    int findOccurrence(int from) const;
    int locateStart() const;
    void selectRange(int from, int to);
    void replaceRange(int from, int to);
    void reportNotFound();

    QTextEdit *m_editor = nullptr;
    QTextDocument *m_document = nullptr;

    QLineEdit *m_findEdit = nullptr;
    QLineEdit *m_replaceEdit = nullptr;
    QCheckBox *m_caseCheckBox = nullptr;
    QLabel *m_statusLabel = nullptr;

    int m_lastMatchEnd = -1;
};
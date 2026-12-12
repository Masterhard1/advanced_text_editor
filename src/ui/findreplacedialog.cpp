#include "ui/findreplacedialog.h"

#include <QCheckBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>

FindReplaceDialog::FindReplaceDialog(QTextEdit *editor, QWidget *parent)
    : QDialog(parent), m_editor(editor), m_document(editor->document())
{
    setWindowTitle(tr("Поиск и замена"));
    setModal(false);
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setMinimumWidth(420);

    m_findEdit = new QLineEdit(this);
    m_findEdit->setObjectName(QStringLiteral("findEdit"));
    m_replaceEdit = new QLineEdit(this);
    m_replaceEdit->setObjectName(QStringLiteral("replaceEdit"));
    m_caseCheckBox = new QCheckBox(tr("С учётом регистра"), this);
    m_caseCheckBox->setObjectName(QStringLiteral("caseCheck"));
    m_statusLabel = new QLabel(this);
    m_statusLabel->setObjectName(QStringLiteral("statusLabel"));

    auto *findNextButton = new QPushButton(tr("Найти далее"), this);
    findNextButton->setObjectName(QStringLiteral("findNextButton"));
    auto *replaceButton = new QPushButton(tr("Заменить"), this);
    replaceButton->setObjectName(QStringLiteral("replaceButton"));
    auto *replaceAllButton = new QPushButton(tr("Заменить всё"), this);
    replaceAllButton->setObjectName(QStringLiteral("replaceAllButton"));
    auto *closeButton = new QPushButton(tr("Закрыть"), this);
    closeButton->setObjectName(QStringLiteral("closeButton"));

    connect(findNextButton, &QPushButton::clicked, this, &FindReplaceDialog::findNext);
    connect(replaceButton, &QPushButton::clicked, this, &FindReplaceDialog::replaceCurrent);
    connect(replaceAllButton, &QPushButton::clicked, this, &FindReplaceDialog::replaceAll);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::hide);
    connect(m_findEdit, &QLineEdit::returnPressed, this, &FindReplaceDialog::findNext);
    connect(m_replaceEdit, &QLineEdit::returnPressed, this, &FindReplaceDialog::replaceCurrent);

    auto *layout = new QGridLayout(this);
    layout->addWidget(new QLabel(tr("Найти:"), this), 0, 0);
    layout->addWidget(m_findEdit, 0, 1, 1, 2);
    layout->addWidget(new QLabel(tr("Заменить:"), this), 1, 0);
    layout->addWidget(m_replaceEdit, 1, 1, 1, 2);
    layout->addWidget(m_caseCheckBox, 2, 1);
    layout->addWidget(m_statusLabel, 3, 0, 1, 3);

    auto *buttonRow = new QHBoxLayout;
    buttonRow->addWidget(findNextButton);
    buttonRow->addWidget(replaceButton);
    buttonRow->addWidget(replaceAllButton);
    buttonRow->addStretch();
    buttonRow->addWidget(closeButton);
    layout->addLayout(buttonRow, 4, 0, 1, 3);
    layout->setColumnStretch(1, 1);
}

void FindReplaceDialog::setFindTextFromSelection()
{
    m_lastMatchEnd = -1;
    const QString selection = m_editor->textCursor().selectedText();
    if (!selection.isEmpty() && !selection.contains(QLatin1Char('\n'))) {
        m_findEdit->setText(selection);
        m_findEdit->setFocus();
        m_findEdit->selectAll();
    }
}

QTextDocument::FindFlags FindReplaceDialog::findFlags() const
{
    return m_caseCheckBox->isChecked() ? QTextDocument::FindCaseSensitively
                                       : QTextDocument::FindFlags();
}

int FindReplaceDialog::findOccurrence(int from) const
{
    const QTextCursor cursor = m_document->find(m_findEdit->text(), from, findFlags());
    return cursor.isNull() ? -1 : cursor.selectionStart();
}

int FindReplaceDialog::locateStart() const
{
    if (m_lastMatchEnd >= 0)
        return m_lastMatchEnd;

    const QTextCursor cursor = m_editor->textCursor();
    if (cursor.hasSelection())
        return cursor.selectionEnd();
    return cursor.position();
}

void FindReplaceDialog::selectRange(int from, int to)
{
    QTextCursor cursor = m_editor->textCursor();
    cursor.setPosition(from);
    cursor.setPosition(to, QTextCursor::KeepAnchor);
    m_editor->setTextCursor(cursor);
    m_editor->ensureCursorVisible();
}

void FindReplaceDialog::replaceRange(int from, int to)
{
    QTextCursor cursor = m_editor->textCursor();
    cursor.setPosition(from);
    cursor.setPosition(to, QTextCursor::KeepAnchor);
    cursor.insertText(m_replaceEdit->text());
}

void FindReplaceDialog::reportNotFound()
{
    m_statusLabel->setText(tr("Не найдено"));
}

void FindReplaceDialog::findNext()
{
    const QString needle = m_findEdit->text();
    if (needle.isEmpty()) {
        reportNotFound();
        return;
    }

    const int start = locateStart();
    int pos = findOccurrence(start);
    if (pos < 0 && start > 0)
        pos = findOccurrence(0);
    if (pos < 0) {
        m_lastMatchEnd = -1;
        reportNotFound();
        return;
    }

    m_statusLabel->clear();
    m_lastMatchEnd = pos + needle.length();
    selectRange(pos, m_lastMatchEnd);
}

void FindReplaceDialog::replaceCurrent()
{
    const QString needle = m_findEdit->text();
    if (needle.isEmpty()) {
        reportNotFound();
        return;
    }

    const QTextCursor cursor = m_editor->textCursor();
    if (cursor.hasSelection() &&
        cursor.selectedText().compare(needle, m_caseCheckBox->isChecked()
                                                  ? Qt::CaseSensitive
                                                  : Qt::CaseInsensitive) == 0) {
        replaceRange(cursor.selectionStart(), cursor.selectionEnd());
        m_lastMatchEnd = -1;
        m_statusLabel->clear();
        return;
    }

    const int start = locateStart();
    int pos = findOccurrence(start);
    if (pos < 0 && start > 0)
        pos = findOccurrence(0);
    if (pos < 0) {
        m_lastMatchEnd = -1;
        reportNotFound();
        return;
    }

    replaceRange(pos, pos + needle.length());
    m_lastMatchEnd = -1;
    m_statusLabel->clear();
}

void FindReplaceDialog::replaceAll()
{
    const QString needle = m_findEdit->text();
    if (needle.isEmpty()) {
        reportNotFound();
        return;
    }

    const QString replacement = m_replaceEdit->text();
    int count = 0;
    int pos = findOccurrence(0);
    while (pos >= 0) {
        replaceRange(pos, pos + needle.length());
        ++count;
        pos = findOccurrence(pos + replacement.length());
    }

    m_lastMatchEnd = -1;
    if (count == 0) {
        reportNotFound();
    } else {
        m_statusLabel->setText(tr("Заменено: %1").arg(count));
    }
}
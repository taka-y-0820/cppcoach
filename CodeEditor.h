#ifndef CODEEDITOR_H
#define CODEEDITOR_H

#include <QPlainTextEdit>
#include <QObject>
#include <QWidget>
#include <QCompleter>
#include <QStringListModel>

class CppHighlighter;
class LineNumberArea;

class CodeEditor : public QPlainTextEdit {
    Q_OBJECT

public:
    CodeEditor(QWidget *parent = nullptr);

    void lineNumberAreaPaintEvent(QPaintEvent *event);
    int lineNumberAreaWidth();

protected:
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *e) override;

private slots:
    void updateLineNumberAreaWidth(int newBlockCount);
    void highlightCurrentLine();
    void updateLineNumberArea(const QRect &, int);

private:
    void toggleComment();
    void insertCompletion(const QString &completion);
    void insertIndent();
    void removeIndent();
    void formatCode();

    QWidget *lineNumberArea;
    QCompleter *completer;
    QString safePrefix();
    QTimer *completionTimer;
    CppHighlighter* highlighter;

    static const int TAB_WIDTH = 4; // インデント時のタブ幅

};

#endif

#include "CodeEditor.h"
#include "LineNumberArea.h"
#include "SafeCompleter.h"
#include "CppHighlighter.h"

#include <QPainter>
#include <QTextBlock>
#include <QKeyEvent>
#include <QAbstractItemView>
#include <QScrollBar>
#include <QRegularExpression>
#include <QTimer>
#include <QStringView>

CodeEditor::CodeEditor(QWidget *parent) : QPlainTextEdit(parent) {
    lineNumberArea = new LineNumberArea(this);

    connect(this, &CodeEditor::blockCountChanged,
            this, &CodeEditor::updateLineNumberAreaWidth);
    connect(this, &CodeEditor::updateRequest,
            this, &CodeEditor::updateLineNumberArea);
    connect(this, &CodeEditor::cursorPositionChanged,
            this, &CodeEditor::highlightCurrentLine);

    updateLineNumberAreaWidth(0);
    highlightCurrentLine();
    highlighter = new CppHighlighter(this->document());

    completer = new SafeCompleter(this);
    completer->setCaseSensitivity(Qt::CaseInsensitive);
    completer->setWidget(this);

    // words モデルを設定
    QStringList words = {
        "#include", "<iostream>", "<vector>", "<algorithm>",
        "int", "long", "double", "float", "char", "string",
        "vector", "map", "set", "unordered_map", "unordered_set",
        "queue", "priority_queue", "stack", "pair",
        "for", "while", "if", "else", "return",
        "namespace", "std", "cout", "cin", "endl",
        "push_back", "size", "begin", "end", "using"
    };

    auto *model = new QStringListModel(words, completer);
    completer->setModel(model);
    (void)completer->popup();

    connect(
        completer, QOverload<const QString &>::of(&QCompleter::activated),
        this, &CodeEditor::insertCompletion
        );
}

int CodeEditor::lineNumberAreaWidth() {
    int digits = 1;
    int max = qMax(1, blockCount());
    while (max >= 10) {
        max /= 10;
        digits++;
    }
    int space = 4 + fontMetrics().horizontalAdvance(QLatin1Char('9')) * digits;
    return space;
}

void CodeEditor::updateLineNumberAreaWidth(int) {
    setViewportMargins(lineNumberAreaWidth(), 0, 0, 0);
}

void CodeEditor::updateLineNumberArea(const QRect &rect, int dy) {
    if (dy)
        lineNumberArea->scroll(0, dy);
    else
        lineNumberArea->update(0, rect.y(), lineNumberArea->width(), rect.height());

    if (rect.contains(viewport()->rect()))
        updateLineNumberAreaWidth(0);
}

void CodeEditor::resizeEvent(QResizeEvent *event) {
    QPlainTextEdit::resizeEvent(event);

    QRect cr = contentsRect();
    lineNumberArea->setGeometry(QRect(cr.left(), cr.top(), lineNumberAreaWidth(), cr.height()));
}

void CodeEditor::lineNumberAreaPaintEvent(QPaintEvent *event) {
    QPainter painter(lineNumberArea);
    painter.fillRect(event->rect(), QColor(30, 30, 30));

    QTextBlock block = firstVisibleBlock();
    int blockNumber = block.blockNumber();
    int top = static_cast<int>(blockBoundingGeometry(block).translated(contentOffset()).top());
    int bottom = top + static_cast<int>(blockBoundingRect(block).height());

    while (block.isValid() && top <= event->rect().bottom()) {
        if (block.isVisible() && bottom >= event->rect().top()) {
            QString number = QString::number(blockNumber + 1);
            painter.setPen(QColor(180, 180, 180));
            painter.drawText(0, top, lineNumberArea->width(), fontMetrics().height(),
                             Qt::AlignRight, number);
        }

        block = block.next();
        top = bottom;
        bottom = top + static_cast<int>(blockBoundingRect(block).height());
        blockNumber++;
    }
}

void CodeEditor::highlightCurrentLine() {
    QList<QTextEdit::ExtraSelection> extraSelections;

    QTextEdit::ExtraSelection selection;
    QColor lineColor = QColor(Qt::yellow).lighter(160);

    selection.format.setBackground(lineColor);
    selection.format.setProperty(QTextFormat::FullWidthSelection, true);
    selection.cursor = textCursor();
    selection.cursor.clearSelection();
    extraSelections.append(selection);

    setExtraSelections(extraSelections);
}

void CodeEditor::keyPressEvent(QKeyEvent *e)
{
    // ===== Ctrl+S: コードフォーマット =====
    if (e->modifiers() & Qt::ControlModifier && e->key() == Qt::Key_S) {
        formatCode();
        return;
    }

    // ===== Ctrl+L: コメント切り替え =====
    if (e->modifiers() & Qt::ControlModifier && e->key() == Qt::Key_L) {
        toggleComment();
        return;
    }

    // ===== 補完候補が表示中の特殊キー処理 =====
    // ← これを Tab/Shift+Tab チェックより前に移動！
    if (completer && completer->popup()->isVisible()) {
        switch (e->key()) {
        case Qt::Key_Enter:
        case Qt::Key_Return:
            // 補完を確定
            e->ignore();
            return;
        case Qt::Key_Escape:
            // 補完をキャンセル
            completer->popup()->hide();
            return;
        case Qt::Key_Tab:
            // ✅ Tab で補完を選択
            insertCompletion(completer->currentCompletion());
            return;
        case Qt::Key_Backtab:
            // Shift+Tab でも補完を確定する場合
            e->ignore();
            return;
        case Qt::Key_Up:
        case Qt::Key_Down:
            // 補完リスト内での上下移動
            e->ignore();
            return;
        default:
            break;
        }
    }

    // ===== Tab キー: インデント追加（補完が非表示の時のみ） =====
    if (e->key() == Qt::Key_Tab) {
        insertIndent();
        return;
    }

    // ===== Shift+Tab キー: インデント削除（補完が非表示の時のみ） =====
    if (e->key() == Qt::Key_Backtab) {
        removeIndent();
        return;
    }

    // 2. 括弧・クォートの自動補完
    const QString openers = "([{\'\"";
    const QString closers = ")]}\'\"";

    const QString text = e->text();
    if (text.length() == 1) {
        const QChar c = text[0];
        int idx = openers.indexOf(c);
        if (idx != -1) {
            QChar closing = closers[idx];
            QPlainTextEdit::keyPressEvent(e);
            insertPlainText(QString(closing));
            moveCursor(QTextCursor::Left);
            return;
        }
    }

    // --- 通常のキー入力を処理 ---
    QPlainTextEdit::keyPressEvent(e);
    if (!completer)
        return;

    if (text.isEmpty()) {
        completer->popup()->hide();
        return;
    }

    // --- 入力文字が補完対象かチェック ---
    const QChar c = text.at(0);
    const QString allowedSymbols = "_<>#.:/";
    if (!c.isLetterOrNumber() && !allowedSymbols.contains(c)) {
        completer->popup()->hide();
        return;
    }

    // --- prefix を抽出 ---
    QTextCursor cursor = textCursor();
    cursor.movePosition(QTextCursor::Left, QTextCursor::KeepAnchor, 64);
    QString before = cursor.selectedText();

    QRegularExpression re("([A-Za-z0-9_<>#.:/]+)$");
    QRegularExpressionMatch match = re.match(before);
    QString prefix = match.hasMatch() ? match.captured(1) : "";

    prefix = prefix.remove(QRegularExpression("[^A-Za-z0-9_<>#.:/]"));

    if (prefix.isEmpty()) {
        completer->popup()->hide();
        return;
    }

    // --- 補完候補を更新 ---
    completer->setCompletionPrefix(prefix);
    completer->popup()->setCurrentIndex(completer->completionModel()->index(0, 0));

    QTimer::singleShot(0, this, [this]() {
        if (!completer || !completer->popup())
            return;

        QRect cr = cursorRect();
        cr.setWidth(
            completer->popup()->sizeHintForColumn(0) +
            completer->popup()->verticalScrollBar()->sizeHint().width());
        completer->complete(cr);
    });
}

void CodeEditor::insertCompletion(const QString &completion)
{
    if (!completer || completer->widget() != this)
        return;

    QTextCursor tc = textCursor();

    QTextBlock block = tc.block();
    QString lineText = block.text().left(tc.positionInBlock());

    QRegularExpression re("([A-Za-z0-9_<>#.:/]+)$");
    QRegularExpressionMatch match = re.match(lineText);
    QString prefix = match.hasMatch() ? match.captured(1) : "";

    if (!prefix.isEmpty()) {
        tc.movePosition(QTextCursor::Left, QTextCursor::KeepAnchor, prefix.length());
        tc.removeSelectedText();
    }

    tc.insertText(completion);
    setTextCursor(tc);

    completer->popup()->hide();
}

// ===== タブインデント機能 =====
void CodeEditor::insertIndent() {
    QTextCursor cursor = textCursor();

    // 選択範囲がある場合は、すべての行にインデントを追加
    if (cursor.hasSelection()) {
        cursor.beginEditBlock();

        int start = cursor.selectionStart();
        int end = cursor.selectionEnd();

        cursor.setPosition(start);
        cursor.movePosition(QTextCursor::StartOfLine);

        while (cursor.position() < end) {
            cursor.insertText("    ");  // 4スペース
            end += 4;  // 末尾位置をずらす

            cursor.movePosition(QTextCursor::NextBlock);
            if (cursor.position() >= end) break;
        }

        cursor.endEditBlock();
    } else {
        // 選択範囲がない場合は、カーソル位置に4スペースを挿入
        cursor.insertText("    ");  // 4スペース
    }

    setTextCursor(cursor);
}

// ===== 逆インデント機能 =====
void CodeEditor::removeIndent() {
    QTextCursor cursor = textCursor();

    if (cursor.hasSelection()) {
        // 選択範囲がある場合は、各行の先頭の4スペースを削除
        cursor.beginEditBlock();

        int start = cursor.selectionStart();
        int end = cursor.selectionEnd();

        cursor.setPosition(start);
        cursor.movePosition(QTextCursor::StartOfLine);

        while (cursor.position() < end) {
            QTextBlock block = cursor.block();
            QString text = block.text();

            // 行の先頭から4スペース（またはそれ以下）を削除
            if (text.startsWith("    ")) {
                cursor.deleteChar();
                cursor.deleteChar();
                cursor.deleteChar();
                cursor.deleteChar();
                end -= 4;  // 末尾位置を戻す
            } else if (text.startsWith(" ")) {
                // スペースが4未満の場合は、あるだけ削除
                int spaceCount = 0;
                for (QChar ch : text) {
                    if (ch == ' ') spaceCount++;
                    else break;
                }
                for (int i = 0; i < spaceCount; ++i) {
                    cursor.deleteChar();
                }
                end -= spaceCount;
            }

            cursor.movePosition(QTextCursor::NextBlock);
            if (cursor.position() >= end) break;
        }

        cursor.endEditBlock();
    } else {
        // 選択範囲がない場合は、現在行の先頭の4スペースを削除
        cursor.movePosition(QTextCursor::StartOfLine);

        QTextBlock block = cursor.block();
        QString text = block.text();

        if (text.startsWith("    ")) {
            cursor.deleteChar();
            cursor.deleteChar();
            cursor.deleteChar();
            cursor.deleteChar();
        } else if (text.startsWith(" ")) {
            // スペースが4未満の場合は、あるだけ削除
            int spaceCount = 0;
            for (QChar ch : text) {
                if (ch == ' ') spaceCount++;
                else break;
            }
            for (int i = 0; i < spaceCount; ++i) {
                cursor.deleteChar();
            }
        }
    }

    setTextCursor(cursor);
}

// ===== コードフォーマット機能 =====
void CodeEditor::formatCode() {
    QTextCursor cursor = textCursor();
    cursor.beginEditBlock();

    // 全選択
    cursor.movePosition(QTextCursor::Start);
    cursor.movePosition(QTextCursor::End, QTextCursor::KeepAnchor);

    QString code = cursor.selectedText();
    QString formatted;

    int indentLevel = 0;
    bool inString = false;
    bool inSingleQuote = false;
    bool inLineComment = false;
    bool inBlockComment = false;
    QString trimmedLine;  // 現在の行（トリム済み）

    int i = 0;
    while (i < code.length()) {
        QChar c = code[i];

        // --- ブロックコメント処理 ---
        if (!inString && !inSingleQuote && !inLineComment &&
            i + 1 < code.length() && code[i] == '/' && code[i+1] == '*') {
            inBlockComment = true;
            formatted += "/* ";
            i += 2;
            continue;
        }

        if (inBlockComment) {
            formatted += c;
            if (c == '*' && i + 1 < code.length() && code[i+1] == '/') {
                formatted += code[i+1];
                formatted += " ";
                i += 2;
                inBlockComment = false;
            } else {
                i++;
            }
            continue;
        }

        // --- 行コメント処理 ---
        if (!inString && !inSingleQuote && !inBlockComment &&
            i + 1 < code.length() && code[i] == '/' && code[i+1] == '/') {
            inLineComment = true;
            formatted += "// ";
            i += 2;
            continue;
        }

        if (inLineComment) {
            if (c == '\n') {
                formatted += '\n';
                inLineComment = false;
                i++;
                // 次行のインデント
                for (int j = 0; j < indentLevel; ++j) {
                    formatted += "    ";
                }
                // 既存のスペースをスキップ
                while (i < code.length() && code[i] == ' ') i++;
            } else {
                formatted += c;
                i++;
            }
            continue;
        }

        // --- ダブルクォート文字列処理 ---
        if (c == '"' && !inSingleQuote && (i == 0 || code[i-1] != '\\')) {
            inString = !inString;
            formatted += c;
            i++;
            continue;
        }

        // --- シングルクォート文字列処理 ---
        if (c == '\'' && !inString && (i == 0 || code[i-1] != '\\')) {
            inSingleQuote = !inSingleQuote;
            formatted += c;
            i++;
            continue;
        }

        // 文字列内の文字はそのまま追加
        if (inString || inSingleQuote) {
            formatted += c;
            i++;
            continue;
        }

        // --- 開き括弧 { ---
        if (c == '{') {
            formatted += " {";
            indentLevel++;
            i++;

            // 括弧後の余分なスペースと改行をスキップ
            while (i < code.length() && (code[i] == ' ' || code[i] == '\t')) i++;

            if (i < code.length() && code[i] == '\n') {
                formatted += '\n';
                i++;

                // 次の行のインデント
                for (int j = 0; j < indentLevel; ++j) {
                    formatted += "    ";
                }

                // 既存のスペースをスキップ
                while (i < code.length() && (code[i] == ' ' || code[i] == '\t')) i++;
            }
            continue;
        }

        // --- 閉じ括弧 } ---
        if (c == '}') {
            // インデントレベルを下げる
            indentLevel = qMax(0, indentLevel - 1);

            // 前の行の余分なスペースを削除
            while (!formatted.isEmpty() && formatted.back() == ' ') {
                formatted.chop(1);
            }

            // 改行がない場合は追加
            if (!formatted.isEmpty() && formatted.back() != '\n') {
                formatted += '\n';
            }

            // 正しいインデント量を追加
            for (int j = 0; j < indentLevel; ++j) {
                formatted += "    ";
            }

            formatted += "}";
            i++;

            // 後続のスペースをスキップ
            while (i < code.length() && (code[i] == ' ' || code[i] == '\t')) i++;

            // セミコロンや他の文字がある場合
            if (i < code.length() && code[i] != '\n' && code[i] != ';') {
                formatted += ' ';
            }

            continue;
        }

        // --- セミコロン処理 ---
        if (c == ';') {
            formatted += ";";
            i++;

            // 後続のスペースをスキップ
            while (i < code.length() && code[i] == ' ') i++;

            // セミコロン後は改行
            if (i < code.length() && code[i] != '\n') {
                formatted += '\n';
                i++;

                // 次行のインデント
                for (int j = 0; j < indentLevel; ++j) {
                    formatted += "    ";
                }

                // 既存のスペースをスキップ
                while (i < code.length() && code[i] == ' ') i++;
            } else if (i < code.length() && code[i] == '\n') {
                formatted += '\n';
                i++;

                // 次行のインデント
                for (int j = 0; j < indentLevel; ++j) {
                    formatted += "    ";
                }

                // 既存のスペースをスキップ
                while (i < code.length() && code[i] == ' ') i++;
            }
            continue;
        }

        // --- 改行処理 ---
        if (c == '\n') {
            // 前の行の余分なスペースを削除
            while (!formatted.isEmpty() && formatted.back() == ' ') {
                formatted.chop(1);
            }

            formatted += '\n';
            i++;

            // 次行のインデント
            for (int j = 0; j < indentLevel; ++j) {
                formatted += "    ";
            }

            // 既存のスペースをスキップ
            while (i < code.length() && (code[i] == ' ' || code[i] == '\t')) i++;

            continue;
        }

        // --- 複数のスペースを1つに統一 ---
        if (c == ' ' || c == '\t') {
            // 前の文字がスペースでなければ、1つのスペースを追加
            if (!formatted.isEmpty() && formatted.back() != ' ' &&
                formatted.back() != '\n' && formatted.back() != '\t') {
                formatted += ' ';
            }
            i++;

            // 後続のスペースをスキップ
            while (i < code.length() && (code[i] == ' ' || code[i] == '\t')) i++;

            continue;
        }

        // --- 通常の文字 ---
        formatted += c;
        i++;
    }

    // 最後の余分なスペースを削除
    while (!formatted.isEmpty() && formatted.back() == ' ') {
        formatted.chop(1);
    }

    // フォーマット済みコードで全体を置き換え
    cursor.removeSelectedText();
    cursor.insertText(formatted);

    cursor.endEditBlock();
    setTextCursor(cursor);
}

// ヘルパ: ドキュメントの任意位置から文字列を取得
static inline QString textAt(QTextDocument* doc, int pos, int len) {
    QTextCursor c(doc);
    c.setPosition(pos);
    c.setPosition(pos + len, QTextCursor::KeepAnchor);
    return c.selectedText();
}

void CodeEditor::toggleComment() {
    QTextCursor cur = textCursor();
    cur.beginEditBlock();

    qDebug() << QT_VERSION_STR;

    if (!cur.hasSelection()) {
        // 単一行は // のトグル
        cur.movePosition(QTextCursor::StartOfLine);
        cur.movePosition(QTextCursor::EndOfLine, QTextCursor::KeepAnchor);
        QString line = cur.selectedText();
        QStringView view(line);
        cur.movePosition(QTextCursor::StartOfLine);

        int idx = line.indexOf("//");
        if (idx >= 0) {
            // 解除（// と直後の空白1つを削除）
            cur.movePosition(QTextCursor::Right, QTextCursor::MoveAnchor, idx);
            cur.deleteChar(); // '/'
            cur.deleteChar(); // '/'
            if (view.mid(idx + 2).startsWith(u' ')) cur.deleteChar();
        } else {
            // 追加
            cur.insertText("// ");
        }
        cur.endEditBlock();
        return;
    }

    // === ここから範囲選択: ブロックコメント /* ... */ をトグル ===
    int selStart = cur.selectionStart();
    int selEnd   = cur.selectionEnd();

    QTextCursor head(document());
    head.setPosition(selStart);
    head.movePosition(QTextCursor::StartOfBlock);
    const int blockStartPos = head.position();

    QTextCursor tail(document());
    int adjustEndPos = std::max(selStart, selEnd - 1);
    tail.setPosition(adjustEndPos);
    tail.movePosition(QTextCursor::EndOfBlock);
    const int blockEndPos = tail.position();

    bool hasStart2 = (textAt(document(), blockStartPos, 2) == "/*");
    bool hasStart3 = (textAt(document(), blockStartPos, 3) == "/* ");
    bool hasEnd2   = (blockEndPos >= 2 && textAt(document(), blockEndPos - 2, 2) == "*/");
    bool hasEnd3   = (blockEndPos >= 3 && textAt(document(), blockEndPos - 3, 3) == " */");

    bool hasBlockPair = ( (hasStart2 || hasStart3) && (hasEnd2 || hasEnd3) );

    if (hasBlockPair) {
        int endLen   = hasEnd3 ? 3 : 2;
        int startLen = hasStart3 ? 3 : 2;

        QTextCursor delTail(document());
        delTail.setPosition(blockEndPos - endLen);
        delTail.setPosition(blockEndPos, QTextCursor::KeepAnchor);
        delTail.removeSelectedText();

        QTextCursor delHead(document());
        delHead.setPosition(blockStartPos);
        delHead.setPosition(blockStartPos + startLen, QTextCursor::KeepAnchor);
        delHead.removeSelectedText();
    } else {
        QTextCursor insHead(document());
        insHead.setPosition(blockStartPos);
        insHead.insertText("/* ");

        QTextCursor insTail(document());
        insTail.setPosition(blockEndPos + 3);
        insTail.insertText(" */");
    }

    cur.endEditBlock();
}

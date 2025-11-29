#ifndef TESTCASE_H
#define TESTCASE_H

#include <QString>
#include <QJsonObject>
#include <QDateTime>

/**
 * @enum TestResult
 * @brief テスト実行結果の判定
 */
enum class TestResult {
    NotRun,      // 未実行
    Accepted,    // AC (正解)
    WrongAnswer, // WA (不正解)
    TimeLimitExceeded,  // TLE (時間超過)
    RuntimeError,       // RE (実行時エラー)
    CompileError        // CE (コンパイルエラー)
};

/**
 * @class TestCase
 * @brief テストケースを表すクラス
 *
 * 入力、期待される出力、説明などを保持します
 * JSONとの相互変換にも対応しています
 */
class TestCase {
public:
    TestCase();
    TestCase(const QString& input, const QString& expectedOutput, const QString& description = "");

    // ゲッター
    QString getId() const;
    QString getInput() const;
    QString getExpectedOutput() const;
    QString getActualOutput() const;
    QString getDescription() const;
    TestResult getResult() const;
    qint64 getExecutionTimeMs() const;
    QString getErrorMessage() const;
    QDateTime getLastRunTime() const;

    // セッター
    void setId(const QString& id);
    void setInput(const QString& input);
    void setExpectedOutput(const QString& output);
    void setDescription(const QString& desc);
    void setActualOutput(const QString& output);
    void setResult(TestResult result);
    void setExecutionTimeMs(qint64 ms);
    void setErrorMessage(const QString& msg);
    void setLastRunTime(const QDateTime& time);

    // JSON変換
    QJsonObject toJson() const;
    static TestCase fromJson(const QJsonObject& json);

    // ユーティリティ
    bool isPassed() const;
    void reset();
    QString getResultString() const;

private:
    QString id;
    QString input;
    QString expectedOutput;
    QString actualOutput;
    QString description;
    TestResult result = TestResult::NotRun;
    qint64 executionTimeMs = 0;
    QString errorMessage;
    QDateTime lastRunTime;
};

#endif // TESTCASE_H

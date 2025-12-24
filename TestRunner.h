#ifndef TESTRUNNER_H
#define TESTRUNNER_H

#include "testcase.h"
#include <QString>
#include <QProcess>
#include <QObject>

// Forward declaration
class TestCaseManager;

/**
 * @class TestRunner
 * @brief テスト実行エンジン
 *
 * 機能：
 * - ソースコードのコンパイル
 * - テストケースの入力流し込み
 * - 出力と期待値の自動比較
 * - タイムアウト判定
 * - 実行時間・エラーメッセージの収集
 */
class TestRunner : public QObject {
    Q_OBJECT

public:
    TestRunner(QObject *parent = nullptr);
    ~TestRunner();

    // テスト実行
    bool compileCpp(const QString& cppCode, QString& outExePath, QString& outErrorMsg);
    bool runSingleTest(TestCase& testcase, const QString& exePath, int timeoutMs);
    bool runAllTests(TestCaseManager& manager, const QString& exePath, int timeoutMs);

    // 実行キャンセル
    void cancelRun();

signals:
    void testFinished(int testIndex, const TestCase& result);
    void allTestsFinished();
    void compileFinished(bool success, const QString& errorMsg);

private:
    bool compareOutputs(const QString& expected, const QString& actual) const;
    QString normalizeOutput(const QString& output) const;
    QString getCompilerPath() const;
    QString getTempDirectory() const;

    QProcess* currentProcess = nullptr;
    bool cancelRequested = false;
};

#endif // TESTRUNNER_H

#include "testrunner.h"
#include "testcasemanager.h"
#include "configmanager.h"
#include <QFile>
#include <QDir>
#include <QDateTime>
#include <QElapsedTimer>
#include <QDebug>
#include <QStandardPaths>
#include <QThread>

TestRunner::TestRunner(QObject *parent)
    : QObject(parent)
{
}

TestRunner::~TestRunner() {
    if (currentProcess) {
        currentProcess->kill();
        delete currentProcess;
    }
}

QString TestRunner::getCompilerPath() const {
    return ConfigManager::instance().getCompilerPath();
}

QString TestRunner::getTempDirectory() const {
    return QStandardPaths::writableLocation(QStandardPaths::TempLocation) + "/cppcoach";
}

bool TestRunner::compileCpp(const QString& cppCode, QString& outExePath, QString& outErrorMsg) {
    // テンポラリディレクトリを作成
    QString tempDir = getTempDirectory();
    QDir dir;
    if (!dir.exists(tempDir)) {
        dir.mkpath(tempDir);
    }

    // ソースファイルを書き込み
    QString tempCpp = tempDir + "/temp.cpp";
    QString tempExe = tempDir + "/temp.exe";

    QFile sourceFile(tempCpp);
    if (!sourceFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        outErrorMsg = "Error: Cannot write temporary source file";
        return false;
    }
    sourceFile.write(cppCode.toUtf8());
    sourceFile.close();

    // コンパイル実行
    QProcess compileProcess;
    compileProcess.setWorkingDirectory(tempDir);

    QString compiler = getCompilerPath();
    QStringList args = { tempCpp, "-o", tempExe, "-std=c++20", "-O2" };

    compileProcess.start(compiler, args);

    if (!compileProcess.waitForFinished(10000)) {  // 10秒でタイムアウト
        outErrorMsg = "Compilation timeout";
        compileProcess.kill();
        return false;
    }

    // コンパイルエラーをチェック
    QString stderrOutput = compileProcess.readAllStandardError();
    if (!stderrOutput.isEmpty()) {
        outErrorMsg = stderrOutput;
        return false;
    }

    // 実行ファイルが生成されたかを確認
    if (!QFile::exists(tempExe)) {
        outErrorMsg = "Failed to generate executable";
        return false;
    }

    outExePath = tempExe;
    return true;
}

bool TestRunner::runSingleTest(TestCase& testcase, const QString& exePath, int timeoutMs) {
    if (cancelRequested) {
        return false;
    }

    // 実行ファイルの存在確認
    if (!QFile::exists(exePath)) {
        testcase.setResult(TestResult::RuntimeError);
        testcase.setErrorMessage("Executable not found");
        return false;
    }

    // プロセス生成
    if (currentProcess) {
        delete currentProcess;
    }
    currentProcess = new QProcess();

    currentProcess->setProcessChannelMode(QProcess::MergedChannels);

    // 実行時間計測開始
    QElapsedTimer timer;
    timer.start();

    currentProcess->start(exePath);

    // 入力をプロセスに流す
    currentProcess->write(testcase.getInput().toUtf8());
    currentProcess->closeWriteChannel();

    // タイムアウト時間分待機
    if (!currentProcess->waitForFinished(timeoutMs)) {
        currentProcess->kill();
        currentProcess->waitForFinished();

        testcase.setResult(TestResult::TimeLimitExceeded);
        testcase.setExecutionTimeMs(timer.elapsed());
        testcase.setLastRunTime(QDateTime::currentDateTime());

        delete currentProcess;
        currentProcess = nullptr;
        return false;
    }

    qint64 elapsedMs = timer.elapsed();
    testcase.setExecutionTimeMs(elapsedMs);
    testcase.setLastRunTime(QDateTime::currentDateTime());

    // 実行時エラーをチェック
    if (currentProcess->exitCode() != 0) {
        QString stderrOutput = currentProcess->readAllStandardError();
        testcase.setResult(TestResult::RuntimeError);
        testcase.setErrorMessage(stderrOutput);

        delete currentProcess;
        currentProcess = nullptr;
        return false;
    }

    // 出力を取得
    QString actualOutput = currentProcess->readAllStandardOutput();
    testcase.setActualOutput(actualOutput);

    delete currentProcess;
    currentProcess = nullptr;

    // 出力を比較
    bool isCorrect = compareOutputs(testcase.getExpectedOutput(), actualOutput);

    if (isCorrect) {
        testcase.setResult(TestResult::Accepted);
    } else {
        testcase.setResult(TestResult::WrongAnswer);
    }

    return isCorrect;
}

bool TestRunner::runAllTests(TestCaseManager& manager, const QString& exePath, int timeoutMs) {
    int totalCount = manager.getTestCaseCount();
    int passedCount = 0;

    for (int i = 0; i < totalCount; ++i) {
        if (cancelRequested) {
            break;
        }

        TestCase& tc = manager.getTestCase(i);
        bool result = runSingleTest(tc, exePath, timeoutMs);

        if (result) {
            passedCount++;
        }

        // シグナルを発行
        emit testFinished(i, tc);

        // UI更新のために短い遅延
        QThread::msleep(10);
    }

    emit allTestsFinished();

    qDebug() << "Test run finished:" << passedCount << "/" << totalCount << "passed";
    return passedCount == totalCount;
}

void TestRunner::cancelRun() {
    cancelRequested = true;
    if (currentProcess) {
        currentProcess->kill();
    }
}

bool TestRunner::compareOutputs(const QString& expected, const QString& actual) const {
    QString normalizedExpected = normalizeOutput(expected);
    QString normalizedActual = normalizeOutput(actual);

    return normalizedExpected == normalizedActual;
}

QString TestRunner::normalizeOutput(const QString& output) const {
    // 末尾の空白・改行を除去
    QString normalized = output;
    while (!normalized.isEmpty() && normalized.back().isSpace()) {
        normalized.chop(1);
    }
    return normalized;
}

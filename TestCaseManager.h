#ifndef TESTCASEMANAGER_H
#define TESTCASEMANAGER_H

#include "testcase.h"
#include <QVector>
#include <QJsonObject>
#include <QJsonDocument>

/**
 * @class TestCaseManager
 * @brief テストケースのJSONベース管理クラス
 *
 * スケーラビリティを考慮：
 * - テストケースが多い場合のページング対応
 * - キャッシング機構（読み込み性能向上）
 * - 検索・フィルタ機能
 *
 * JSONスキーマ:
 * {
 *   "metadata": {
 *     "problem": "ABC001-A",
 *     "difficulty": "gray",
 *     "totalCount": 100
 *   },
 *   "testcases": [
 *     { ... }, { ... }
 *   ]
 * }
 */
class TestCaseManager {
public:
    TestCaseManager();
    ~TestCaseManager();

    // テストケース操作
    void addTestCase(const TestCase& tc);
    void removeTestCase(int index);
    void removeTestCaseById(const QString& id);
    void updateTestCase(int index, const TestCase& tc);
    TestCase& getTestCase(int index);
    const TestCase& getTestCaseConst(int index) const;
    int getTestCaseCount() const;

    // 検索・フィルタ
    int findTestCaseIndex(const QString& id) const;
    QVector<int> searchTestCases(const QString& keyword) const;

    // ファイル操作
    bool loadFromFile(const QString& filePath);
    bool saveToFile(const QString& filePath);

    // メタデータ操作
    void setProblemName(const QString& name);
    void setDifficulty(const QString& difficulty);
    QString getProblemName() const;
    QString getDifficulty() const;

    // ページング対応
    QVector<TestCase> getTestCasesInRange(int offset, int limit) const;

    // その他
    void clear();
    bool isEmpty() const;
    int getPassedCount() const;
    int getFailedCount() const;
    qint64 getTotalExecutionTimeMs() const;

    // JSON直接操作
    QJsonObject toJson() const;
    bool fromJson(const QJsonObject& json);

private:
    QVector<TestCase> testcases;
    QString problemName;
    QString difficulty;

    bool validateJsonStructure(const QJsonObject& json);
};

#endif // TESTCASEMANAGER_H

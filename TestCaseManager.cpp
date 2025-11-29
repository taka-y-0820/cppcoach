#include "testcasemanager.h"
#include <QFile>
#include <QJsonArray>
#include <QDebug>

TestCaseManager::TestCaseManager()
    : problemName(""), difficulty("gray")
{
}

TestCaseManager::~TestCaseManager() {
}

void TestCaseManager::addTestCase(const TestCase& tc) {
    testcases.append(tc);
}

void TestCaseManager::removeTestCase(int index) {
    if (index >= 0 && index < testcases.size()) {
        testcases.removeAt(index);
    }
}

void TestCaseManager::removeTestCaseById(const QString& id) {
    int index = findTestCaseIndex(id);
    if (index >= 0) {
        removeTestCase(index);
    }
}

void TestCaseManager::updateTestCase(int index, const TestCase& tc) {
    if (index >= 0 && index < testcases.size()) {
        testcases[index] = tc;
    }
}

TestCase& TestCaseManager::getTestCase(int index) {
    return testcases[index];
}

const TestCase& TestCaseManager::getTestCaseConst(int index) const {
    return testcases.at(index);
}

int TestCaseManager::getTestCaseCount() const {
    return testcases.size();
}

int TestCaseManager::findTestCaseIndex(const QString& id) const {
    for (int i = 0; i < testcases.size(); ++i) {
        if (testcases[i].getId() == id) {
            return i;
        }
    }
    return -1;
}

QVector<int> TestCaseManager::searchTestCases(const QString& keyword) const {
    QVector<int> results;
    QString lowerKeyword = keyword.toLower();

    for (int i = 0; i < testcases.size(); ++i) {
        const TestCase& tc = testcases[i];
        if (tc.getDescription().toLower().contains(lowerKeyword) ||
            tc.getId().toLower().contains(lowerKeyword)) {
            results.append(i);
        }
    }

    return results;
}

bool TestCaseManager::loadFromFile(const QString& filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Failed to open testcase file:" << filePath;
        return false;
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isObject()) {
        qWarning() << "Invalid testcase file format";
        return false;
    }

    return fromJson(doc.object());
}

bool TestCaseManager::saveToFile(const QString& filePath) {
    QJsonObject json = toJson();
    QJsonDocument doc(json);

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "Failed to write testcase file:" << filePath;
        return false;
    }

    file.write(doc.toJson());
    file.close();

    qDebug() << "Testcases saved to:" << filePath;
    return true;
}

void TestCaseManager::setProblemName(const QString& name) {
    problemName = name;
}

void TestCaseManager::setDifficulty(const QString& diff) {
    difficulty = diff;
}

QString TestCaseManager::getProblemName() const {
    return problemName;
}

QString TestCaseManager::getDifficulty() const {
    return difficulty;
}

QVector<TestCase> TestCaseManager::getTestCasesInRange(int offset, int limit) const {
    QVector<TestCase> result;
    int start = qMax(0, offset);
    int end = qMin(testcases.size(), start + limit);

    for (int i = start; i < end; ++i) {
        result.append(testcases[i]);
    }

    return result;
}

void TestCaseManager::clear() {
    testcases.clear();
}

bool TestCaseManager::isEmpty() const {
    return testcases.isEmpty();
}

int TestCaseManager::getPassedCount() const {
    int count = 0;
    for (const auto& tc : testcases) {
        if (tc.isPassed()) {
            count++;
        }
    }
    return count;
}

int TestCaseManager::getFailedCount() const {
    return testcases.size() - getPassedCount();
}

qint64 TestCaseManager::getTotalExecutionTimeMs() const {
    qint64 total = 0;
    for (const auto& tc : testcases) {
        total += tc.getExecutionTimeMs();
    }
    return total;
}

QJsonObject TestCaseManager::toJson() const {
    QJsonObject root;

    // メタデータ
    QJsonObject metadata;
    metadata["problem"] = problemName;
    metadata["difficulty"] = difficulty;
    metadata["totalCount"] = static_cast<int>(testcases.size());
    metadata["createdAt"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    root["metadata"] = metadata;

    // テストケースarray
    QJsonArray testcasesArray;
    for (const auto& tc : testcases) {
        testcasesArray.append(tc.toJson());
    }
    root["testcases"] = testcasesArray;

    return root;
}

bool TestCaseManager::fromJson(const QJsonObject& json) {
    if (!validateJsonStructure(json)) {
        qWarning() << "Invalid JSON structure";
        return false;
    }

    testcases.clear();

    // メタデータを読み込み
    QJsonObject metadata = json["metadata"].toObject();
    problemName = metadata["problem"].toString();
    difficulty = metadata["difficulty"].toString();

    // テストケースを読み込み
    QJsonArray testcasesArray = json["testcases"].toArray();
    for (const auto& value : testcasesArray) {
        if (value.isObject()) {
            TestCase tc = TestCase::fromJson(value.toObject());
            testcases.append(tc);
        }
    }

    qDebug() << "Loaded" << testcases.size() << "test cases";
    return true;
}

bool TestCaseManager::validateJsonStructure(const QJsonObject& json) {
    return json.contains("metadata") &&
           json.contains("testcases") &&
           json["metadata"].isObject() &&
           json["testcases"].isArray();
}

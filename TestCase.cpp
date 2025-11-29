#include "testcase.h"
#include <QJsonDocument>
#include <QUuid>

TestCase::TestCase()
    : id(QUuid::createUuid().toString(QUuid::WithoutBraces))
{
}

TestCase::TestCase(const QString& input, const QString& expectedOutput, const QString& description)
    : id(QUuid::createUuid().toString(QUuid::WithoutBraces))
    , input(input)
    , expectedOutput(expectedOutput)
    , description(description)
{
}

QString TestCase::getId() const {
    return id;
}

QString TestCase::getInput() const {
    return input;
}

QString TestCase::getExpectedOutput() const {
    return expectedOutput;
}

QString TestCase::getActualOutput() const {
    return actualOutput;
}

QString TestCase::getDescription() const {
    return description;
}

TestResult TestCase::getResult() const {
    return result;
}

qint64 TestCase::getExecutionTimeMs() const {
    return executionTimeMs;
}

QString TestCase::getErrorMessage() const {
    return errorMessage;
}

QDateTime TestCase::getLastRunTime() const {
    return lastRunTime;
}

void TestCase::setId(const QString& id) {
    this->id = id;
}

void TestCase::setInput(const QString& input) {
    this->input = input;
}

void TestCase::setExpectedOutput(const QString& output) {
    this->expectedOutput = output;
}

void TestCase::setDescription(const QString& desc) {
    this->description = desc;
}

void TestCase::setActualOutput(const QString& output) {
    this->actualOutput = output;
}

void TestCase::setResult(TestResult result) {
    this->result = result;
}

void TestCase::setExecutionTimeMs(qint64 ms) {
    this->executionTimeMs = ms;
}

void TestCase::setErrorMessage(const QString& msg) {
    this->errorMessage = msg;
}

void TestCase::setLastRunTime(const QDateTime& time) {
    this->lastRunTime = time;
}

QJsonObject TestCase::toJson() const {
    QJsonObject obj;
    obj["id"] = id;
    obj["input"] = input;
    obj["expectedOutput"] = expectedOutput;
    obj["actualOutput"] = actualOutput;
    obj["description"] = description;
    obj["result"] = getResultString();
    obj["executionTimeMs"] = static_cast<int>(executionTimeMs);
    obj["errorMessage"] = errorMessage;
    obj["lastRunTime"] = lastRunTime.toString(Qt::ISODate);
    return obj;
}

TestCase TestCase::fromJson(const QJsonObject& json) {
    TestCase tc;
    tc.setId(json["id"].toString());
    tc.setInput(json["input"].toString());
    tc.setExpectedOutput(json["expectedOutput"].toString());
    tc.setActualOutput(json["actualOutput"].toString());
    tc.setDescription(json["description"].toString());
    tc.setExecutionTimeMs(json["executionTimeMs"].toInt());
    tc.setErrorMessage(json["errorMessage"].toString());

    QString resultStr = json["result"].toString();
    if (resultStr == "AC") tc.setResult(TestResult::Accepted);
    else if (resultStr == "WA") tc.setResult(TestResult::WrongAnswer);
    else if (resultStr == "TLE") tc.setResult(TestResult::TimeLimitExceeded);
    else if (resultStr == "RE") tc.setResult(TestResult::RuntimeError);
    else if (resultStr == "CE") tc.setResult(TestResult::CompileError);
    else tc.setResult(TestResult::NotRun);

    QString timeStr = json["lastRunTime"].toString();
    if (!timeStr.isEmpty()) {
        tc.setLastRunTime(QDateTime::fromString(timeStr, Qt::ISODate));
    }

    return tc;
}

bool TestCase::isPassed() const {
    return result == TestResult::Accepted;
}

void TestCase::reset() {
    actualOutput.clear();
    result = TestResult::NotRun;
    executionTimeMs = 0;
    errorMessage.clear();
    lastRunTime = QDateTime();
}

QString TestCase::getResultString() const {
    switch (result) {
    case TestResult::Accepted:
        return "AC";
    case TestResult::WrongAnswer:
        return "WA";
    case TestResult::TimeLimitExceeded:
        return "TLE";
    case TestResult::RuntimeError:
        return "RE";
    case TestResult::CompileError:
        return "CE";
    default:
        return "?";
    }
}

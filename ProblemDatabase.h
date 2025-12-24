#ifndef PROBLEMDATABASE_H
#define PROBLEMDATABASE_H

#include <QString>
#include <QList>
#include <QSqlDatabase>
#include <QSqlError>

// Problem 構造体
struct Problem {
    int id;
    QString title;
    QString description;
    QString inputFormat;
    QString outputFormat;
    QString sampleInput;
    QString sampleOutput;
    QString difficulty;
    QString category;
    QString createdAt;
    QString updatedAt;

    // デフォルトコンストラクタ
    Problem() : id(0) {}
};

class ProblemDatabase {
public:
    ProblemDatabase();
    ~ProblemDatabase();

    // データベース初期化
    bool initialize(const QString &dbPath = "problems.db");

    // 問題操作
    bool addProblem(const Problem &problem);
    bool updateProblem(const Problem &problem);
    bool deleteProblem(int id);

    // 問題取得
    Problem getProblem(int id);
    QList<Problem> getAllProblems();
    QList<Problem> searchProblems(const QString &keyword);
    QList<Problem> filterByDifficulty(const QString &difficulty);
    QList<Problem> filterByCategory(const QString &category);

    // ヘルパー
    QString getLastError() const;
    bool isConnected() const;

private:
    QSqlDatabase db;
    QString lastError;

    bool createTableIfNotExists();
};

#endif // PROBLEMDATABASE_H

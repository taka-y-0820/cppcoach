#include "ProblemDatabase.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlRecord>
#include <QDebug>
#include <QDateTime>

ProblemDatabase::ProblemDatabase() {
}

ProblemDatabase::~ProblemDatabase() {
    if (db.isOpen()) {
        db.close();
    }
}

bool ProblemDatabase::initialize(const QString &dbPath) {
    // SQLite ドライバを使用してデータベースを作成/接続
    db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName(dbPath);

    if (!db.open()) {
        lastError = "Failed to open database: " + db.lastError().text();
        qDebug() << lastError;
        return false;
    }

    qDebug() << "Database connected successfully";
    return createTableIfNotExists();
}

bool ProblemDatabase::createTableIfNotExists() {
    QSqlQuery query;

    QString createTableSQL = R"(
        CREATE TABLE IF NOT EXISTS problems (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            title TEXT NOT NULL,
            description TEXT,
            input_format TEXT,
            output_format TEXT,
            sample_input TEXT,
            sample_output TEXT,
            difficulty TEXT,
            category TEXT,
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
            updated_at DATETIME DEFAULT CURRENT_TIMESTAMP
        )
    )";

    if (!query.exec(createTableSQL)) {
        lastError = "Failed to create table: " + query.lastError().text();
        qDebug() << lastError;
        return false;
    }

    qDebug() << "Table created successfully";
    return true;
}

bool ProblemDatabase::addProblem(const Problem &problem) {
    QSqlQuery query;
    query.prepare(
        "INSERT INTO problems (title, description, input_format, output_format, "
        "sample_input, sample_output, difficulty, category) "
        "VALUES (:title, :description, :input_format, :output_format, "
        ":sample_input, :sample_output, :difficulty, :category)"
    );

    query.addBindValue(problem.title);
    query.addBindValue(problem.description);
    query.addBindValue(problem.inputFormat);
    query.addBindValue(problem.outputFormat);
    query.addBindValue(problem.sampleInput);
    query.addBindValue(problem.sampleOutput);
    query.addBindValue(problem.difficulty);
    query.addBindValue(problem.category);

    if (!query.exec()) {
        lastError = "Failed to add problem: " + query.lastError().text();
        qDebug() << lastError;
        return false;
    }

    qDebug() << "Problem added successfully";
    return true;
}

bool ProblemDatabase::updateProblem(const Problem &problem) {
    QSqlQuery query;
    query.prepare(
        "UPDATE problems SET title = :title, description = :description, "
        "input_format = :input_format, output_format = :output_format, "
        "sample_input = :sample_input, sample_output = :sample_output, "
        "difficulty = :difficulty, category = :category, "
        "updated_at = CURRENT_TIMESTAMP WHERE id = :id"
        );

    query.addBindValue(problem.title);
    query.addBindValue(problem.description);
    query.addBindValue(problem.inputFormat);
    query.addBindValue(problem.outputFormat);
    query.addBindValue(problem.sampleInput);
    query.addBindValue(problem.sampleOutput);
    query.addBindValue(problem.difficulty);
    query.addBindValue(problem.category);
    query.addBindValue(problem.id);

    if (!query.exec()) {
        lastError = "Failed to update problem: " + query.lastError().text();
        qDebug() << lastError;
        return false;
    }

    qDebug() << "Problem updated successfully";
    return true;
}

bool ProblemDatabase::deleteProblem(int id) {
    QSqlQuery query;
    query.prepare("DELETE FROM problems WHERE id = :id");
    query.addBindValue(id);

    if (!query.exec()) {
        lastError = "Failed to delete problem: " + query.lastError().text();
        qDebug() << lastError;
        return false;
    }

    qDebug() << "Problem deleted successfully";
    return true;
}

Problem ProblemDatabase::getProblem(int id) {
    Problem problem;
    problem.id = 0;  // 初期化

    QSqlQuery query;
    query.prepare("SELECT * FROM problems WHERE id = :id");
    query.addBindValue(id);

    if (!query.exec()) {
        lastError = "Failed to get problem: " + query.lastError().text();
        qDebug() << lastError;
        return problem;
    }

    if (query.next()) {
        problem.id = query.value("id").toInt();
        problem.title = query.value("title").toString();
        problem.description = query.value("description").toString();
        problem.inputFormat = query.value("input_format").toString();
        problem.outputFormat = query.value("output_format").toString();
        problem.sampleInput = query.value("sample_input").toString();
        problem.sampleOutput = query.value("sample_output").toString();
        problem.difficulty = query.value("difficulty").toString();
        problem.category = query.value("category").toString();
        problem.createdAt = query.value("created_at").toString();
        problem.updatedAt = query.value("updated_at").toString();
    }

    return problem;
}

QList<Problem> ProblemDatabase::getAllProblems() {
    QList<Problem> problems;
    QSqlQuery query("SELECT * FROM problems ORDER BY id DESC");

    if (!query.exec()) {
        lastError = "Failed to get all problems: " + query.lastError().text();
        qDebug() << lastError;
        return problems;
    }

    while (query.next()) {
        Problem problem;
        problem.id = query.value("id").toInt();
        problem.title = query.value("title").toString();
        problem.description = query.value("description").toString();
        problem.inputFormat = query.value("input_format").toString();
        problem.outputFormat = query.value("output_format").toString();
        problem.sampleInput = query.value("sample_input").toString();
        problem.sampleOutput = query.value("sample_output").toString();
        problem.difficulty = query.value("difficulty").toString();
        problem.category = query.value("category").toString();
        problem.createdAt = query.value("created_at").toString();
        problem.updatedAt = query.value("updated_at").toString();

        problems.append(problem);
    }

    return problems;
}

QList<Problem> ProblemDatabase::searchProblems(const QString &keyword) {
    QList<Problem> problems;
    QSqlQuery query;
    query.prepare(
        "SELECT * FROM problems WHERE title LIKE ? "
        "ORDER BY id DESC"
        );

    query.addBindValue("%" + keyword + "%");

    if (!query.exec()) {
        lastError = "Failed to search problems: " + query.lastError().text();
        qDebug() << lastError;
        return problems;
    }

    while (query.next()) {
        Problem problem;
        problem.id = query.value("id").toInt();
        problem.title = query.value("title").toString();
        problem.description = query.value("description").toString();
        problem.inputFormat = query.value("input_format").toString();
        problem.outputFormat = query.value("output_format").toString();
        problem.sampleInput = query.value("sample_input").toString();
        problem.sampleOutput = query.value("sample_output").toString();
        problem.difficulty = query.value("difficulty").toString();
        problem.category = query.value("category").toString();
        problem.createdAt = query.value("created_at").toString();
        problem.updatedAt = query.value("updated_at").toString();

        problems.append(problem);
    }

    return problems;
}

QList<Problem> ProblemDatabase::filterByDifficulty(const QString &difficulty) {
    QList<Problem> problems;
    QSqlQuery query;
    query.prepare("SELECT * FROM problems WHERE difficulty = :difficulty ORDER BY id DESC");
    query.addBindValue(difficulty);

    if (!query.exec()) {
        lastError = "Failed to filter by difficulty: " + query.lastError().text();
        qDebug() << lastError;
        return problems;
    }

    while (query.next()) {
        Problem problem;
        problem.id = query.value("id").toInt();
        problem.title = query.value("title").toString();
        problem.description = query.value("description").toString();
        problem.inputFormat = query.value("input_format").toString();
        problem.outputFormat = query.value("output_format").toString();
        problem.sampleInput = query.value("sample_input").toString();
        problem.sampleOutput = query.value("sample_output").toString();
        problem.difficulty = query.value("difficulty").toString();
        problem.category = query.value("category").toString();
        problem.createdAt = query.value("created_at").toString();
        problem.updatedAt = query.value("updated_at").toString();

        problems.append(problem);
    }

    return problems;
}

QList<Problem> ProblemDatabase::filterByCategory(const QString &category) {
    QList<Problem> problems;
    QSqlQuery query;
    query.prepare("SELECT * FROM problems WHERE category = :category ORDER BY id DESC");
    query.addBindValue(category);

    if (!query.exec()) {
        lastError = "Failed to filter by category: " + query.lastError().text();
        qDebug() << lastError;
        return problems;
    }

    while (query.next()) {
        Problem problem;
        problem.id = query.value("id").toInt();
        problem.title = query.value("title").toString();
        problem.description = query.value("description").toString();
        problem.inputFormat = query.value("input_format").toString();
        problem.outputFormat = query.value("output_format").toString();
        problem.sampleInput = query.value("sample_input").toString();
        problem.sampleOutput = query.value("sample_output").toString();
        problem.difficulty = query.value("difficulty").toString();
        problem.category = query.value("category").toString();
        problem.createdAt = query.value("created_at").toString();
        problem.updatedAt = query.value("updated_at").toString();

        problems.append(problem);
    }

    return problems;
}

QString ProblemDatabase::getLastError() const {
    return lastError;
}

bool ProblemDatabase::isConnected() const {
    return db.isOpen();
}

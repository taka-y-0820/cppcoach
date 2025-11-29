#include "testcasepanel.h"
#include "testcasemanager.h"
#include "testrunner.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QSplitter>
#include <QGroupBox>
#include <QDateTime>
#include <QDebug>
#include <QThread>

TestCasePanel::TestCasePanel(QWidget *parent)
    : QWidget(parent), testRunner(new TestRunner(this))
{
    setupUI();

    // TestRunnerのシグナルを接続
    connect(testRunner, QOverload<int, const TestCase&>::of(&TestRunner::testFinished),
            this, &TestCasePanel::onTestFinished);
    connect(testRunner, &TestRunner::allTestsFinished,
            this, &TestCasePanel::onAllTestsFinished);
}

TestCasePanel::~TestCasePanel() {
}

void TestCasePanel::setupUI() {
    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    // === ツールバー ===
    QHBoxLayout* toolbarLayout = new QHBoxLayout();

    addButton = new QPushButton("Add Test Case");
    deleteButton = new QPushButton("Delete");
    runButton = new QPushButton("Run Selected");
    runAllButton = new QPushButton("Run All");
    saveButton = new QPushButton("Save");

    connect(addButton, &QPushButton::clicked, this, &TestCasePanel::onAddClicked);
    connect(deleteButton, &QPushButton::clicked, this, &TestCasePanel::onDeleteClicked);
    connect(runButton, &QPushButton::clicked, this, &TestCasePanel::onRunClicked);
    connect(runAllButton, &QPushButton::clicked, this, &TestCasePanel::onRunAllClicked);
    connect(saveButton, &QPushButton::clicked, this, &TestCasePanel::onSaveClicked);

    searchEdit = new QLineEdit();
    searchEdit->setPlaceholderText("Search test cases...");
    connect(searchEdit, &QLineEdit::textChanged, this, &TestCasePanel::onSearchTextChanged);

    toolbarLayout->addWidget(addButton);
    toolbarLayout->addWidget(deleteButton);
    toolbarLayout->addWidget(runButton);
    toolbarLayout->addWidget(runAllButton);
    toolbarLayout->addWidget(saveButton);
    toolbarLayout->addStretch();
    toolbarLayout->addWidget(searchEdit);

    mainLayout->addLayout(toolbarLayout);

    // === メイン領域（分割） ===
    QSplitter* splitter = new QSplitter(Qt::Vertical);

    // === テストケーステーブル ===
    testcaseTable = new QTableWidget();
    testcaseTable->setColumnCount(5);
    testcaseTable->setHorizontalHeaderLabels({"ID", "Description", "Result", "Time (ms)", "Last Run"});
    testcaseTable->horizontalHeader()->setStretchLastSection(true);
    testcaseTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    testcaseTable->setSelectionMode(QAbstractItemView::SingleSelection);
    testcaseTable->setMaximumHeight(250);

    connect(testcaseTable, &QTableWidget::itemSelectionChanged,
            this, &TestCasePanel::onTableSelectionChanged);

    splitter->addWidget(testcaseTable);

    // === 詳細パネル ===
    QWidget* detailsWidget = new QWidget();
    QVBoxLayout* detailsLayout = new QVBoxLayout(detailsWidget);

    // 入力
    QGroupBox* inputGroup = new QGroupBox("Input");
    QVBoxLayout* inputLayout = new QVBoxLayout();
    inputEdit = new QTextEdit();
    inputEdit->setPlaceholderText("Test case input...");
    connect(inputEdit, &QTextEdit::textChanged, this, &TestCasePanel::onInputTextChanged);
    inputLayout->addWidget(inputEdit);
    inputGroup->setLayout(inputLayout);
    inputGroup->setMaximumHeight(120);

    // 期待出力
    QGroupBox* outputGroup = new QGroupBox("Expected Output");
    QVBoxLayout* outputLayout = new QVBoxLayout();
    outputEdit = new QTextEdit();
    outputEdit->setPlaceholderText("Expected output...");
    connect(outputEdit, &QTextEdit::textChanged, this, &TestCasePanel::onOutputTextChanged);
    outputLayout->addWidget(outputEdit);
    outputGroup->setLayout(outputLayout);
    outputGroup->setMaximumHeight(120);

    // 説明
    QGroupBox* descGroup = new QGroupBox("Description");
    QVBoxLayout* descLayout = new QVBoxLayout();
    descriptionEdit = new QTextEdit();
    descriptionEdit->setPlaceholderText("Test case description (optional)...");
    connect(descriptionEdit, &QTextEdit::textChanged, this, &TestCasePanel::onDescriptionTextChanged);
    descLayout->addWidget(descriptionEdit);
    descGroup->setLayout(descLayout);
    descGroup->setMaximumHeight(100);

    detailsLayout->addWidget(inputGroup);
    detailsLayout->addWidget(outputGroup);
    detailsLayout->addWidget(descGroup);

    splitter->addWidget(detailsWidget);

    mainLayout->addWidget(splitter);

    // === 統計情報 ===
    statisticsLabel = new QLabel("No test cases loaded");
    statisticsLabel->setStyleSheet("QLabel { background-color: #f0f0f0; padding: 8px; }");
    mainLayout->addWidget(statisticsLabel);

    setLayout(mainLayout);
}

void TestCasePanel::loadTestCases(const TestCaseManager& manager) {
    testcaseManager = manager;
    updateTable();
    updateStatistics();
}

void TestCasePanel::updateTable() {
    testcaseTable->setRowCount(0);

    int totalCount = testcaseManager.getTestCaseCount();
    if (totalCount == 0) {
        return;
    }

    // ページング計算
    int offset = currentPage * ITEMS_PER_PAGE;
    int limit = ITEMS_PER_PAGE;

    QVector<TestCase> testcases = testcaseManager.getTestCasesInRange(offset, limit);

    for (int i = 0; i < testcases.size(); ++i) {
        const TestCase& tc = testcases[i];
        testcaseTable->insertRow(i);

        // ID
        QTableWidgetItem* idItem = new QTableWidgetItem(tc.getId().left(8));
        testcaseTable->setItem(i, 0, idItem);

        // Description
        QTableWidgetItem* descItem = new QTableWidgetItem(tc.getDescription());
        testcaseTable->setItem(i, 1, descItem);

        // Result
        QTableWidgetItem* resultItem = new QTableWidgetItem(tc.getResultString());
        testcaseTable->setItem(i, 2, resultItem);

        // Time
        QTableWidgetItem* timeItem = new QTableWidgetItem(QString::number(tc.getExecutionTimeMs()));
        testcaseTable->setItem(i, 3, timeItem);

        // Last Run
        QString lastRunStr = tc.getLastRunTime().toString("HH:mm:ss");
        QTableWidgetItem* lastRunItem = new QTableWidgetItem(lastRunStr);
        testcaseTable->setItem(i, 4, lastRunItem);

        // 結果に応じて背景色を変更
        highlightTestCaseRow(i, tc);
    }
}

void TestCasePanel::highlightTestCaseRow(int row, const TestCase& tc) {
    QColor color;
    switch (tc.getResult()) {
    case TestResult::Accepted:
        color = QColor(144, 238, 144); // ライトグリーン
        break;
    case TestResult::WrongAnswer:
        color = QColor(255, 182, 193); // ライトピンク
        break;
    case TestResult::TimeLimitExceeded:
        color = QColor(255, 239, 213); // パパイアホイップ
        break;
    case TestResult::RuntimeError:
        color = QColor(255, 160, 122); // ライトサーモン
        break;
    case TestResult::CompileError:
        color = QColor(211, 211, 211); // ライトグレー
        break;
    default:
        color = QColor(255, 255, 255); // 白
    }

    for (int col = 0; col < testcaseTable->columnCount(); ++col) {
        QTableWidgetItem* item = testcaseTable->item(row, col);
        if (item) {
            item->setBackground(color);
        }
    }
}

void TestCasePanel::updateDetailsPanel(int index) {
    if (index < 0 || index >= testcaseManager.getTestCaseCount()) {
        inputEdit->clear();
        outputEdit->clear();
        descriptionEdit->clear();
        return;
    }

    const TestCase& tc = testcaseManager.getTestCaseConst(index);

    inputEdit->blockSignals(true);
    outputEdit->blockSignals(true);
    descriptionEdit->blockSignals(true);

    inputEdit->setPlainText(tc.getInput());
    outputEdit->setPlainText(tc.getExpectedOutput());
    descriptionEdit->setPlainText(tc.getDescription());

    inputEdit->blockSignals(false);
    outputEdit->blockSignals(false);
    descriptionEdit->blockSignals(false);
}

void TestCasePanel::updateStatistics() {
    int total = testcaseManager.getTestCaseCount();
    int passed = testcaseManager.getPassedCount();
    int failed = testcaseManager.getFailedCount();
    qint64 totalTime = testcaseManager.getTotalExecutionTimeMs();

    QString stats = QString("Total: %1 | Passed: %2 | Failed: %3 | Total Time: %4 ms")
                        .arg(total).arg(passed).arg(failed).arg(totalTime);
    statisticsLabel->setText(stats);
}

void TestCasePanel::onAddClicked() {
    TestCase newTc("", "", "");
    testcaseManager.addTestCase(newTc);
    updateTable();
    updateStatistics();

    // 新しいテストケースを選択
    int newIndex = testcaseManager.getTestCaseCount() - 1;
    testcaseTable->selectRow(newIndex % ITEMS_PER_PAGE);
}

void TestCasePanel::onDeleteClicked() {
    if (currentSelectedIndex >= 0) {
        testcaseManager.removeTestCase(currentSelectedIndex);
        updateTable();
        updateStatistics();
        currentSelectedIndex = -1;
    }
}

void TestCasePanel::onRunClicked() {
    if (currentSelectedIndex >= 0) {
        // TODO: MainWindowからexeパスとtimeoutを取得
        // runSelectedTest(exePath, timeout);
    }
}

void TestCasePanel::onRunAllClicked() {
    // TODO: MainWindowからexeパスとtimeoutを取得
    // runAllTests(exePath, timeout);
}

void TestCasePanel::onTableSelectionChanged() {
    QModelIndexList indexes = testcaseTable->selectionModel()->selectedRows();
    if (!indexes.isEmpty()) {
        int row = indexes.first().row();
        currentSelectedIndex = currentPage * ITEMS_PER_PAGE + row;
        updateDetailsPanel(currentSelectedIndex);
    }
}

void TestCasePanel::onInputTextChanged() {
    if (currentSelectedIndex >= 0) {
        testcaseManager.getTestCase(currentSelectedIndex).setInput(inputEdit->toPlainText());
        emit testCasesChanged();
    }
}

void TestCasePanel::onOutputTextChanged() {
    if (currentSelectedIndex >= 0) {
        testcaseManager.getTestCase(currentSelectedIndex).setExpectedOutput(outputEdit->toPlainText());
        emit testCasesChanged();
    }
}

void TestCasePanel::onDescriptionTextChanged() {
    if (currentSelectedIndex >= 0) {
        testcaseManager.getTestCase(currentSelectedIndex).setDescription(descriptionEdit->toPlainText());
        emit testCasesChanged();
    }
}

void TestCasePanel::onSearchTextChanged(const QString& text) {
    if (text.isEmpty()) {
        updateTable();
        return;
    }

    QVector<int> results = testcaseManager.searchTestCases(text);
    testcaseTable->setRowCount(0);

    for (int i = 0; i < results.size(); ++i) {
        int index = results[i];
        const TestCase& tc = testcaseManager.getTestCaseConst(index);

        testcaseTable->insertRow(i);
        testcaseTable->setItem(i, 0, new QTableWidgetItem(tc.getId().left(8)));
        testcaseTable->setItem(i, 1, new QTableWidgetItem(tc.getDescription()));
        testcaseTable->setItem(i, 2, new QTableWidgetItem(tc.getResultString()));
        testcaseTable->setItem(i, 3, new QTableWidgetItem(QString::number(tc.getExecutionTimeMs())));
        testcaseTable->setItem(i, 4, new QTableWidgetItem(tc.getLastRunTime().toString("HH:mm:ss")));

        highlightTestCaseRow(i, tc);
    }
}

void TestCasePanel::onSaveClicked() {
    // TODO: ファイル保存ダイアログを開く
    // saveTestCasesToFile(filePath);
}

void TestCasePanel::onTestFinished(int testIndex, const TestCase& result) {
    updateStatistics();
    updateTable();
    qDebug() << "Test" << testIndex << "finished:" << result.getResultString();
}

void TestCasePanel::onAllTestsFinished() {
    updateStatistics();
    updateTable();
    qDebug() << "All tests finished";
}

void TestCasePanel::runSelectedTest(const QString& exePath, int timeoutMs) {
    if (currentSelectedIndex >= 0) {
        TestCase& tc = testcaseManager.getTestCase(currentSelectedIndex);
        testRunner->runSingleTest(tc, exePath, timeoutMs);
    }
}

void TestCasePanel::runAllTests(const QString& exePath, int timeoutMs) {
    testRunner->runAllTests(testcaseManager, exePath, timeoutMs);
}

void TestCasePanel::cancelTestRun() {
    testRunner->cancelRun();
}

void TestCasePanel::openTestCasesFile(const QString& filePath) {
    if (testcaseManager.loadFromFile(filePath)) {
        updateTable();
        updateStatistics();
    }
}

void TestCasePanel::saveTestCasesToFile(const QString& filePath) {
    testcaseManager.saveToFile(filePath);
}

TestCaseManager TestCasePanel::getTestCaseManager() const {
    return testcaseManager;
}

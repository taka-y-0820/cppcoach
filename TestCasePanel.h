#ifndef TESTCASEPANEL_H
#define TESTCASEPANEL_H

#include "testcasemanager.h"
#include "testrunner.h"
#include <QWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextEdit>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>

/**
 * @class TestCasePanel
 * @brief テストケース管理・実行のUIパネル
 *
 * UI構成：
 * - 上部：ツールバー（追加・削除・実行・保存ボタン、検索欄）
 * - 中央上：テストケーステーブル（一覧表示、ページング対応）
 * - 中央下：詳細表示領域（入力・期待出力・実行結果）
 * - 下部：統計情報（AC/WA数、実行時間など）
 */
class TestCasePanel : public QWidget {
    Q_OBJECT

public:
    explicit TestCasePanel(QWidget *parent = nullptr);
    ~TestCasePanel();

    // テストケース管理
    void loadTestCases(const TestCaseManager& manager);
    void updateTestCaseDisplay(int index);
    void addNewTestCase();
    void deleteSelectedTestCase();
    void clearAllTestCases();

    // ファイル操作
    void openTestCasesFile(const QString& filePath);
    void saveTestCasesToFile(const QString& filePath);

    // テスト実行関連
    void runSelectedTest(const QString& exePath, int timeoutMs);
    void runAllTests(const QString& exePath, int timeoutMs);
    void cancelTestRun();

    // データアクセス
    TestCaseManager getTestCaseManager() const;

signals:
    void testCaseAdded(const TestCase& tc);
    void testCaseDeleted(int index);
    void testCasesChanged();

private slots:
    void onAddClicked();
    void onDeleteClicked();
    void onRunClicked();
    void onRunAllClicked();
    void onTableSelectionChanged();
    void onInputTextChanged();
    void onOutputTextChanged();
    void onDescriptionTextChanged();
    void onSearchTextChanged(const QString& text);
    void onSaveClicked();
    void onTestFinished(int testIndex, const TestCase& result);
    void onAllTestsFinished();

private:
    void setupUI();
    void updateTable();
    void updateStatistics();
    void highlightTestCaseRow(int index, const TestCase& tc);
    void updateDetailsPanel(int index);

    // UI要素
    QTableWidget* testcaseTable;
    QTextEdit* inputEdit;
    QTextEdit* outputEdit;
    QTextEdit* descriptionEdit;
    QPushButton* addButton;
    QPushButton* deleteButton;
    QPushButton* runButton;
    QPushButton* runAllButton;
    QPushButton* saveButton;
    QLineEdit* searchEdit;
    QLabel* statisticsLabel;

    // データ管理
    TestCaseManager testcaseManager;
    TestRunner* testRunner;
    int currentSelectedIndex = -1;

    // ページング
    static constexpr int ITEMS_PER_PAGE = 20;
    int currentPage = 0;
};

#endif // TESTCASEPANEL_H

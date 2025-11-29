#ifndef PROBLEMWIDGET_H
#define PROBLEMWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QTextEdit>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QComboBox>
#include "ProblemDatabase.h"

class ProblemWidget : public QWidget {
    Q_OBJECT

public:
    explicit ProblemWidget(QWidget *parent = nullptr);

    // データベース初期化と設定
    void initialize(ProblemDatabase *db);

public slots:
    // 検索・フィルタリング
    void onSearchTextChanged(const QString &text);
    void onItemCountChanged(int index);
    void refreshProblemList();
    void switchToSearchMode();

private slots:
    // ページング関連
    void onPrevPageClicked();
    void onNextPageClicked();

    // 問題選択
    void onProblemSelected(int row, int column);
    void onTableHeaderClicked(int logicalIndex);

signals:
    void modeChanged(bool isDetailMode);  // true: 詳細モード, false: 検索モード

private:
    void setupUI();
    void addTestData();
    void displayProblem(const Problem &problem);
    void updatePagination();
    void switchToDetailMode();
    void sortProblems(int columnIndex);

    // ===== UI コンポーネント（検索モード） =====
    QTableWidget *problemTableWidget;

    // ページング関連
    QPushButton *prevButton;
    QPushButton *nextButton;
    QLabel *pageLabel;
    QComboBox *itemCountCombo;

    // ===== UI コンポーネント（詳細モード） =====
    QLabel *titleLabel;
    QLabel *difficultyLabel;
    QLabel *categoryLabel;
    QTextEdit *descriptionDisplay;
    QTextEdit *inputFormatDisplay;
    QTextEdit *outputFormatDisplay;
    QTextEdit *sampleInputDisplay;
    QTextEdit *sampleOutputDisplay;
    QWidget *detailWidget;

    // ===== データベース・状態管理 =====
    ProblemDatabase *problemDb;
    Problem selectedProblem;
    QList<Problem> filteredProblems;

    int currentPage;
    int itemsPerPage;
    int totalPages;
    QString currentSearchKeyword;

    // ソート関連
    int sortColumnIndex;
    bool sortAscending;

    // テーブルカラムインデックス
    enum ColumnIndex {
        COL_TITLE = 0,
        COL_DIFFICULTY = 1,
        COL_CATEGORY = 2,
        COL_CREATED_AT = 3
    };
};

#endif // PROBLEMWIDGET_H

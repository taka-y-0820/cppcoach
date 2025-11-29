#include "ProblemWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QFrame>
#include <QHeaderView>
#include <QDebug>
#include <algorithm>

ProblemWidget::ProblemWidget(QWidget *parent)
    : QWidget(parent), problemDb(nullptr), currentPage(1), itemsPerPage(10),
    totalPages(1), sortColumnIndex(-1), sortAscending(true) {
    setupUI();
}

void ProblemWidget::setupUI() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(6, 6, 6, 6);
    mainLayout->setSpacing(6);

    // ===== 検索モードのコンテンツ =====
    QWidget *searchModeWidget = new QWidget();
    QVBoxLayout *searchModeLayout = new QVBoxLayout(searchModeWidget);
    searchModeLayout->setContentsMargins(0, 0, 0, 0);
    searchModeLayout->setSpacing(6);

    // ===== 問題テーブル =====
    problemTableWidget = new QTableWidget();
    problemTableWidget->setColumnCount(4);
    problemTableWidget->setHorizontalHeaderLabels({"タイトル", "難易度", "カテゴリ", "作成日"});

    // テーブルのスタイル設定
    problemTableWidget->setStyleSheet(
        "QTableWidget {"
        "  background-color: #ffffff;"
        "  border: 1px solid #d0d0d0;"
        "  border-radius: 4px;"
        "}"
        "QTableWidget::item {"
        "  padding: 4px;"
        "  border-bottom: 1px solid #f0f0f0;"
        "}"
        "QTableWidget::item:selected {"
        "  background-color: #007ACC;"
        "  color: #ffffff;"
        "}"
        "QHeaderView::section {"
        "  background-color: #f5f5f5;"
        "  color: #333;"
        "  padding: 4px;"
        "  border: none;"
        "  border-right: 1px solid #d0d0d0;"
        "  border-bottom: 1px solid #d0d0d0;"
        "  font-weight: bold;"
        "}"
        );

    // テーブルの設定
    problemTableWidget->horizontalHeader()->setStretchLastSection(false);
    problemTableWidget->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    problemTableWidget->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    problemTableWidget->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    problemTableWidget->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);

    problemTableWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    problemTableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    problemTableWidget->clearSelection();

    // ヘッダークリックでソート
    connect(problemTableWidget->horizontalHeader(), &QHeaderView::sectionClicked,
            this, &ProblemWidget::onTableHeaderClicked);

    // テーブル行選択でシグナル発出
    connect(problemTableWidget, &QTableWidget::cellClicked,
            this, &ProblemWidget::onProblemSelected);

    // 行の高さを調整
    problemTableWidget->verticalHeader()->setDefaultSectionSize(32);
    problemTableWidget->verticalHeader()->setVisible(false);

    searchModeLayout->addWidget(problemTableWidget, 1);

    // ページネーション + 表示件数
    QHBoxLayout *paginationLayout = new QHBoxLayout();
    paginationLayout->setContentsMargins(0, 0, 0, 0);
    paginationLayout->setSpacing(6);

    // 前へボタン
    prevButton = new QPushButton("◀ 前へ");
    prevButton->setMaximumWidth(80);
    prevButton->setStyleSheet(
        "QPushButton {"
        "  background-color: #f5f5f5;"
        "  border: 1px solid #d0d0d0;"
        "  border-radius: 4px;"
        "  padding: 4px 8px;"
        "}"
        "QPushButton:hover {"
        "  background-color: #e8e8e8;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #d0d0d0;"
        "}"
        );
    connect(prevButton, &QPushButton::clicked,
            this, &ProblemWidget::onPrevPageClicked);
    paginationLayout->addWidget(prevButton);

    // ページ番号
    pageLabel = new QLabel("1");
    pageLabel->setStyleSheet("color: #666; font-size: 10pt;");
    pageLabel->setMinimumWidth(100);
    paginationLayout->addWidget(pageLabel);

    // 次へボタン
    nextButton = new QPushButton("次へ ▶");
    nextButton->setMaximumWidth(80);
    nextButton->setStyleSheet(
        "QPushButton {"
        "  background-color: #f5f5f5;"
        "  border: 1px solid #d0d0d0;"
        "  border-radius: 4px;"
        "  padding: 4px 8px;"
        "}"
        "QPushButton:hover {"
        "  background-color: #e8e8e8;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #d0d0d0;"
        "}"
        );
    connect(nextButton, &QPushButton::clicked,
            this, &ProblemWidget::onNextPageClicked);
    paginationLayout->addWidget(nextButton);

    paginationLayout->addStretch();

    // 表示件数
    QLabel *countLabel = new QLabel("表示件数:");
    countLabel->setStyleSheet("color: #666; font-size: 10pt;");
    paginationLayout->addWidget(countLabel);

    itemCountCombo = new QComboBox();
    itemCountCombo->addItems({"10", "25", "50", "100"});
    itemCountCombo->setMaximumWidth(80);
    itemCountCombo->setStyleSheet(
        "QComboBox {"
        "  background-color: #ffffff;"
        "  border: 1px solid #d0d0d0;"
        "  border-radius: 4px;"
        "  padding: 4px;"
        "}"
        );
    connect(itemCountCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ProblemWidget::onItemCountChanged);
    paginationLayout->addWidget(itemCountCombo);

    searchModeLayout->addLayout(paginationLayout);
    mainLayout->addWidget(searchModeWidget);

    // ===== 詳細モードのコンテンツ =====
    detailWidget = new QWidget();
    QVBoxLayout *detailLayout = new QVBoxLayout(detailWidget);
    detailLayout->setContentsMargins(0, 0, 0, 0);
    detailLayout->setSpacing(6);

    // タイトル + 難易度 + カテゴリ
    QHBoxLayout *headerLayout = new QHBoxLayout();

    titleLabel = new QLabel("Select a problem");
    titleLabel->setStyleSheet("font-weight: bold; font-size: 12pt;");
    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch();

    difficultyLabel = new QLabel();
    difficultyLabel->setStyleSheet("color: #666; font-size: 10pt;");
    headerLayout->addWidget(difficultyLabel);

    categoryLabel = new QLabel();
    categoryLabel->setStyleSheet("color: #666; font-size: 10pt;");
    headerLayout->addWidget(categoryLabel);

    detailLayout->addLayout(headerLayout);

    // セパレータ
    QFrame *separator = new QFrame();
    separator->setFrameShape(QFrame::HLine);
    separator->setStyleSheet("background-color: #d0d0d0;");
    detailLayout->addWidget(separator);

    // スクロールエリア
    QScrollArea *scrollArea = new QScrollArea();
    scrollArea->setWidgetResizable(true);
    scrollArea->setStyleSheet(
        "QScrollArea {"
        "  background-color: #ffffff;"
        "  border: none;"
        "}"
        );

    QWidget *detailContent = new QWidget();
    QVBoxLayout *contentLayout = new QVBoxLayout(detailContent);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(8);

    // 問題文
    contentLayout->addWidget(new QLabel("Problem Description:"));
    descriptionDisplay = new QTextEdit();
    descriptionDisplay->setReadOnly(true);
    descriptionDisplay->setMinimumHeight(80);
    descriptionDisplay->setStyleSheet(
        "QTextEdit {"
        "  background-color: #f9f9f9;"
        "  border: 1px solid #d0d0d0;"
        "  border-radius: 4px;"
        "  padding: 6px;"
        "}"
        );
    contentLayout->addWidget(descriptionDisplay);

    // 入力形式
    contentLayout->addWidget(new QLabel("Input Format:"));
    inputFormatDisplay = new QTextEdit();
    inputFormatDisplay->setReadOnly(true);
    inputFormatDisplay->setMinimumHeight(60);
    inputFormatDisplay->setStyleSheet(
        "QTextEdit {"
        "  background-color: #f9f9f9;"
        "  border: 1px solid #d0d0d0;"
        "  border-radius: 4px;"
        "  padding: 6px;"
        "}"
        );
    contentLayout->addWidget(inputFormatDisplay);

    // 出力形式
    contentLayout->addWidget(new QLabel("Output Format:"));
    outputFormatDisplay = new QTextEdit();
    outputFormatDisplay->setReadOnly(true);
    outputFormatDisplay->setMinimumHeight(60);
    outputFormatDisplay->setStyleSheet(
        "QTextEdit {"
        "  background-color: #f9f9f9;"
        "  border: 1px solid #d0d0d0;"
        "  border-radius: 4px;"
        "  padding: 6px;"
        "}"
        );
    contentLayout->addWidget(outputFormatDisplay);

    // サンプル入力
    contentLayout->addWidget(new QLabel("Sample Input:"));
    sampleInputDisplay = new QTextEdit();
    sampleInputDisplay->setReadOnly(true);
    sampleInputDisplay->setMinimumHeight(60);
    sampleInputDisplay->setStyleSheet(
        "QTextEdit {"
        "  background-color: #f9f9f9;"
        "  border: 1px solid #d0d0d0;"
        "  border-radius: 4px;"
        "  padding: 6px;"
        "  font-family: 'Courier New', monospace;"
        "}"
        );
    contentLayout->addWidget(sampleInputDisplay);

    // サンプル出力
    contentLayout->addWidget(new QLabel("Sample Output:"));
    sampleOutputDisplay = new QTextEdit();
    sampleOutputDisplay->setReadOnly(true);
    sampleOutputDisplay->setMinimumHeight(60);
    sampleOutputDisplay->setStyleSheet(
        "QTextEdit {"
        "  background-color: #f9f9f9;"
        "  border: 1px solid #d0d0d0;"
        "  border-radius: 4px;"
        "  padding: 6px;"
        "  font-family: 'Courier New', monospace;"
        "}"
        );
    contentLayout->addWidget(sampleOutputDisplay);

    contentLayout->addStretch();
    detailContent->setLayout(contentLayout);
    scrollArea->setWidget(detailContent);

    detailLayout->addWidget(scrollArea, 1);
    detailWidget->setLayout(detailLayout);

    // 初期状態は detailWidget を非表示
    detailWidget->setVisible(false);
    mainLayout->addWidget(detailWidget);

    setLayout(mainLayout);
}

void ProblemWidget::initialize(ProblemDatabase *db) {
    problemDb = db;
    addTestData();
    refreshProblemList();
}

void ProblemWidget::addTestData() {
    if (!problemDb) return;

    QList<Problem> existingProblems = problemDb->getAllProblems();
    if (!existingProblems.isEmpty()) {
        qDebug() << "Problems already exist, skipping test data";
        return;
    }

    Problem problem1;
    problem1.title = "A - Hello World";
    problem1.description = "Hello, World! と出力するプログラムを書いてください。";
    problem1.inputFormat = "入力なし";
    problem1.outputFormat = "Hello, World! と出力";
    problem1.sampleInput = "";
    problem1.sampleOutput = "Hello, World!";
    problem1.difficulty = "Easy";
    problem1.category = "String";
    problemDb->addProblem(problem1);

    Problem problem2;
    problem2.title = "B - Sum of Two Numbers";
    problem2.description = "2つの整数 A と B を入力し、その合計を出力するプログラムを書いてください。";
    problem2.inputFormat = "1行目に整数 A と B が空白で区切られて入力されます。\n1 ≤ A, B ≤ 1000";
    problem2.outputFormat = "A + B の結果を出力してください。";
    problem2.sampleInput = "5 3";
    problem2.sampleOutput = "8";
    problem2.difficulty = "Easy";
    problem2.category = "Math";
    problemDb->addProblem(problem2);

    Problem problem3;
    problem3.title = "C - Array Search";
    problem3.description = "配列内に特定の値が存在するか検索するプログラムを書いてください。";
    problem3.inputFormat = "1行目に配列のサイズ N、検索値 X が与えられます。\n2行目に配列の要素が空白で区切られて入力されます。";
    problem3.outputFormat = "値が見つかった場合は \"Found\"、見つからない場合は \"Not Found\" と出力してください。";
    problem3.sampleInput = "5 3\n1 2 3 4 5";
    problem3.sampleOutput = "Found";
    problem3.difficulty = "Easy";
    problem3.category = "Searching";
    problemDb->addProblem(problem3);

    Problem problem4;
    problem4.title = "D - Fibonacci Sequence";
    problem4.description = "N番目のフィボナッチ数を計算するプログラムを書いてください。";
    problem4.inputFormat = "1行目に整数 N が与えられます。\n1 ≤ N ≤ 40";
    problem4.outputFormat = "N番目のフィボナッチ数を出力してください。";
    problem4.sampleInput = "10";
    problem4.sampleOutput = "55";
    problem4.difficulty = "Medium";
    problem4.category = "DP";
    problemDb->addProblem(problem4);

    Problem problem5;
    problem5.title = "E - Graph Traversal";
    problem5.description = "グラフをDFSまたはBFSで探索するプログラムを書いてください。";
    problem5.inputFormat = "1行目に頂点数 V と辺数 E が与えられます。\n次の E 行に辺の情報が与えられます。";
    problem5.outputFormat = "訪問順序を出力してください。";
    problem5.sampleInput = "4 4\n0 1\n0 2\n1 3\n2 3";
    problem5.sampleOutput = "0 1 3 2";
    problem5.difficulty = "Hard";
    problem5.category = "Graph";
    problemDb->addProblem(problem5);

    Problem problem6;
    problem6.title = "F - Sorting Algorithm";
    problem6.description = "与えられた配列をソートするプログラムを書いてください。";
    problem6.inputFormat = "1行目に配列のサイズ N が与えられます。\n2行目に配列の要素が空白で区切られて入力されます。";
    problem6.outputFormat = "ソート後の配列を出力してください。";
    problem6.sampleInput = "5\n5 2 8 1 9";
    problem6.sampleOutput = "1 2 5 8 9";
    problem6.difficulty = "Easy";
    problem6.category = "Sorting";
    problemDb->addProblem(problem6);

    Problem problem7;
    problem7.title = "G - Dynamic Programming";
    problem7.description = "ナップサック問題を解くプログラムを書いてください。";
    problem7.inputFormat = "1行目に品物の個数 N と容量 W が与えられます。\n次の N 行に品物の重さと価値が与えられます。";
    problem7.outputFormat = "最大価値を出力してください。";
    problem7.sampleInput = "3 10\n3 10\n4 15\n5 20";
    problem7.sampleOutput = "35";
    problem7.difficulty = "Hard";
    problem7.category = "DP";
    problemDb->addProblem(problem7);

    Problem problem8;
    problem8.title = "H - Prime Number Check";
    problem8.description = "与えられた数が素数かどうかを判定するプログラムを書いてください。";
    problem8.inputFormat = "1行目に整数 N が与えられます。\n2 ≤ N ≤ 100000";
    problem8.outputFormat = "素数の場合は \"Prime\"、そうでない場合は \"Not Prime\" と出力してください。";
    problem8.sampleInput = "17";
    problem8.sampleOutput = "Prime";
    problem8.difficulty = "Easy";
    problem8.category = "Math";
    problemDb->addProblem(problem8);

    Problem problem9;
    problem9.title = "I - String Matching";
    problem9.description = "文字列内に部分文字列が何回出現するか数えるプログラムを書いてください。";
    problem9.inputFormat = "1行目に元の文字列 S が与えられます。\n2行目に検索文字列 T が与えられます。";
    problem9.outputFormat = "T が S に出現する回数を出力してください。";
    problem9.sampleInput = "abcabcabc\nabc";
    problem9.sampleOutput = "3";
    problem9.difficulty = "Medium";
    problem9.category = "String";
    problemDb->addProblem(problem9);

    Problem problem10;
    problem10.title = "J - Greedy Algorithm";
    problem10.description = "硬貨を用いて与えられた金額を作る際に、最小枚数を求めるプログラムを書いてください。";
    problem10.inputFormat = "1行目に金額 N が与えられます。\n1 ≤ N ≤ 1000000";
    problem10.outputFormat = "最小枚数を出力してください。（硬貨は 1, 5, 10, 50, 100, 500 円）";
    problem10.sampleInput = "123";
    problem10.sampleOutput = "3";
    problem10.difficulty = "Medium";
    problem10.category = "Greedy";
    problemDb->addProblem(problem10);

    qDebug() << "Test data added successfully";
}

void ProblemWidget::onSearchTextChanged(const QString &text) {
    currentSearchKeyword = text;
    currentPage = 1;
    refreshProblemList();
}

void ProblemWidget::onItemCountChanged(int index) {
    int counts[] = {10, 25, 50, 100};
    itemsPerPage = counts[index];
    currentPage = 1;
    refreshProblemList();
}

void ProblemWidget::onPrevPageClicked() {
    if (currentPage > 1) {
        currentPage--;
        refreshProblemList();
    }
}

void ProblemWidget::onNextPageClicked() {
    if (currentPage < totalPages) {
        currentPage++;
        refreshProblemList();
    }
}

void ProblemWidget::refreshProblemList() {
    if (!problemDb) return;

    if (currentSearchKeyword.isEmpty()) {
        filteredProblems = problemDb->getAllProblems();
    } else {
        filteredProblems = problemDb->searchProblems(currentSearchKeyword);
    }

    if (sortColumnIndex != -1) {
        sortProblems(sortColumnIndex);
    }

    totalPages = (filteredProblems.size() + itemsPerPage - 1) / itemsPerPage;
    if (totalPages == 0) totalPages = 1;
    if (currentPage > totalPages) currentPage = totalPages;

    problemTableWidget->setRowCount(0);

    int startIndex = (currentPage - 1) * itemsPerPage;
    int endIndex = qMin(startIndex + itemsPerPage, filteredProblems.size());

    for (int i = startIndex; i < endIndex; ++i) {
        const Problem &problem = filteredProblems[i];

        int row = problemTableWidget->rowCount();
        problemTableWidget->insertRow(row);

        QTableWidgetItem *titleItem = new QTableWidgetItem(problem.title);
        titleItem->setData(Qt::UserRole, problem.id);
        problemTableWidget->setItem(row, COL_TITLE, titleItem);

        QTableWidgetItem *difficultyItem = new QTableWidgetItem(problem.difficulty);
        problemTableWidget->setItem(row, COL_DIFFICULTY, difficultyItem);

        QTableWidgetItem *categoryItem = new QTableWidgetItem(problem.category);
        problemTableWidget->setItem(row, COL_CATEGORY, categoryItem);

        QTableWidgetItem *dateItem = new QTableWidgetItem(problem.createdAt.left(10));
        problemTableWidget->setItem(row, COL_CREATED_AT, dateItem);
    }

    updatePagination();
}

void ProblemWidget::updatePagination() {
    QString pageText = QString("ページ %1 / %2")
                           .arg(currentPage)
                           .arg(totalPages);
    pageLabel->setText(pageText);

    prevButton->setEnabled(currentPage > 1);
    nextButton->setEnabled(currentPage < totalPages);
}

void ProblemWidget::onProblemSelected(int row, int column) {
    Q_UNUSED(column);

    QTableWidgetItem *item = problemTableWidget->item(row, COL_TITLE);
    if (!item) return;

    int problemId = item->data(Qt::UserRole).toInt();

    if (!problemDb) return;

    selectedProblem = problemDb->getProblem(problemId);
    displayProblem(selectedProblem);
    switchToDetailMode();
}

void ProblemWidget::onTableHeaderClicked(int logicalIndex) {
    if (sortColumnIndex == logicalIndex) {
        sortAscending = !sortAscending;
    } else {
        sortColumnIndex = logicalIndex;
        sortAscending = true;
    }

    currentPage = 1;
    refreshProblemList();
}

void ProblemWidget::sortProblems(int columnIndex) {
    std::sort(filteredProblems.begin(), filteredProblems.end(),
              [columnIndex, this](const Problem &a, const Problem &b) {
                  int comparison = 0;

                  switch (columnIndex) {
                  case COL_TITLE:
                      comparison = a.title.compare(b.title, Qt::CaseInsensitive);
                      break;
                  case COL_DIFFICULTY: {
                      QStringList difficultyOrder = {"Easy", "Medium", "Hard"};
                      int aIndex = difficultyOrder.indexOf(a.difficulty);
                      int bIndex = difficultyOrder.indexOf(b.difficulty);
                      comparison = aIndex - bIndex;
                      break;
                  }
                  case COL_CATEGORY:
                      comparison = a.category.compare(b.category, Qt::CaseInsensitive);
                      break;
                  case COL_CREATED_AT:
                      comparison = a.createdAt.compare(b.createdAt);
                      break;
                  default:
                      comparison = 0;
                  }

                  return sortAscending ? comparison < 0 : comparison > 0;
              });
}

void ProblemWidget::displayProblem(const Problem &problem) {
    titleLabel->setText(problem.title);
    difficultyLabel->setText("難易度: " + problem.difficulty);
    categoryLabel->setText("カテゴリ: " + problem.category);

    descriptionDisplay->setPlainText(problem.description);
    inputFormatDisplay->setPlainText(problem.inputFormat);
    outputFormatDisplay->setPlainText(problem.outputFormat);
    sampleInputDisplay->setPlainText(problem.sampleInput);
    sampleOutputDisplay->setPlainText(problem.sampleOutput);
}

void ProblemWidget::switchToDetailMode() {
    problemTableWidget->parentWidget()->setVisible(false);
    detailWidget->setVisible(true);
    emit modeChanged(true);  // 詳細モードに切り替わったことを通知
}

void ProblemWidget::switchToSearchMode() {
    problemTableWidget->parentWidget()->setVisible(true);
    detailWidget->setVisible(false);
    emit modeChanged(false);  // 検索モードに戻ったことを通知
}

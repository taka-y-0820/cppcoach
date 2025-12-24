#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <QFile>
#include <QDir>
#include <QProcess>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QTabBar>
#include "ProblemWidget.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , backButton(nullptr)
{
    ui->setupUi(this);
    setWindowTitle("cppcoach");


    // ===== タブ設定 =====
    ui->tabWidget->setTabText(0, "Problem");
    ui->tabWidget->setTabText(1, "Memo");
    ui->tabWidget->setTabText(2, "Test Cases");
    ui->tabWidget->setTabText(3, "AI Review");

    ui->tabWidget->setCurrentIndex(0);

    QTabBar *tabBar = ui->tabWidget->tabBar();
    tabBar->setMovable(false);
    tabBar->setTabsClosable(false);
    tabBar->setAcceptDrops(false);

    for (int i = 0; i < tabBar->count(); ++i) {
        tabBar->setTabToolTip(i, "");
        tabBar->setTabWhatsThis(i, "");
    }

    ui->tabWidget->setStyleSheet(
        "QTabWidget::pane {"
        "  border: 1px solid #d0d0d0;"
        "  background-color: #ffffff;"
        "}"
        "QTabBar {"
        "  background-color: #f5f5f5;"
        "  border-bottom: 2px solid #d0d0d0;"
        "}"
        "QTabBar::tab {"
        "  background: #666666;"
        "  color: #CCCCCC;"
        "  padding: 6px 14px;"
        "  margin-right: 2px;"
        "  border: none;"
        "  border-top-left-radius: 6px;"
        "  border-top-right-radius: 6px;"
        "  font-weight: 500;"
        "}"
        "QTabBar::tab:selected {"
        "  background: #007ACC;"
        "  color: white;"
        "  border: none;"
        "  padding: 6px 14px;"
        "  font-weight: bold;"
        "}"
        "QTabBar::tab:selected:hover {"
        "  background: #005a9e;"
        "  color: white;"
        "}"
        "QTabBar::tab:hover:!selected {"
        "  background: #3E3E3E;"
        "  color: #ffffff;"
        "  transition: all 0.2s;"
        "}"
        "QTabBar::tab:focus {"
        "  outline: none;"
        "}"
    );

    // メニューバーの設定
    setupMenuBar();

    // コンテキストメニューの設定
    setupContextMenu();

    // --- 上部バー ---
    ui->topFrame->setStyleSheet(
        "QFrame#topFrame {"
        "  background-color: #2c3e50;"
        "  padding: 6px 0px 6px 12px;"
        "  border: none;"
        "}"
        );

    ui->topFrame->setContentsMargins(12, 0, 0, 0);

    // ===== 問題データ =====
    m_allProblems << "A. Hello World"
                  << "B. Sum of Two Numbers"
                  << "C. Factorial Calculation"
                  << "D. Prime Number Check"
                  << "E. Fibonacci Sequence"
                  << "F. Array Sorting"
                  << "G. String Reversal"
                  << "H. Binary Search"
                  << "I. Dynamic Programming"
                  << "J. Graph Traversal";

    // ===== searchBox の設定 =====
    ui->searchBox->setPlaceholderText("Search or Select Problem...");
    ui->searchBox->setMaximumWidth(300);
    QPixmap pixmap(":/icons/search.svg");
    QIcon icon(pixmap);
    ui->searchBox->addAction(icon, QLineEdit::LeadingPosition);

    // ===== Back ボタンをコード側で動的に作成 =====
    backButton = new QPushButton("◀ Back");
    backButton->setMaximumWidth(100);
    backButton->setStyleSheet(
        "QPushButton {"
        "  background-color: #ffffff;"
        "  border: none;"
        "  border-radius: 4px;"
        "  padding: 6px 12px;"
        "  font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "  background-color: #f0f0f0;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #e0e0e0;"
        "}"
        );
    backButton->setVisible(false);

    // ===== topFrame のレイアウトを取得・拡張 =====
    QHBoxLayout *topLayout = qobject_cast<QHBoxLayout*>(ui->topFrame->layout());
    if (!topLayout) {
        topLayout = new QHBoxLayout(ui->topFrame);
        topLayout->setContentsMargins(0, 0, 0, 0);
        topLayout->setSpacing(8);
    }

    // searchBox が既に追加されている場合は削除
    while (topLayout->count() > 0) {
        QLayoutItem *item = topLayout->takeAt(0);
        if (item->widget() != ui->searchBox) {
            delete item;
        }
    }

    // 左側：searchBox
    topLayout->addWidget(ui->searchBox);

    // 左側：Back ボタン（初期非表示）
    topLayout->addWidget(backButton);

    // 右側：スペーサー
    topLayout->addStretch();

    // ===== ProblemWidget の初期化 =====
    problemDb.initialize("problems.db");

    ProblemWidget *problemWidget = qobject_cast<ProblemWidget*>(ui->problemWidget);
    if (problemWidget) {
        problemWidget->initialize(&problemDb);
        qDebug() << "ProblemWidget initialized successfully";

        // ===== searchBox と ProblemWidget を連携 =====
        if (ui->searchBox) {
            connect(ui->searchBox, &QLineEdit::textChanged,
                    problemWidget, &ProblemWidget::onSearchTextChanged);
            qDebug() << "searchBox connected to ProblemWidget";
        }

        // ===== ProblemWidget のモード変更シグナルを接続 =====
        connect(problemWidget, QOverload<bool>::of(&ProblemWidget::modeChanged),
                this, &MainWindow::onProblemWidgetModeChanged);

        // ===== Back ボタンをクリックで検索モードに戻す =====
        connect(backButton, &QPushButton::clicked, this, [problemWidget]() {
            problemWidget->switchToSearchMode();
        });

    } else {
        qDebug() << "ERROR: problemWidget is nullptr!";
    }
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::onProblemWidgetModeChanged(bool isDetailMode) {
    if (isDetailMode) {
        // 詳細モード：searchBox を非表示、Back ボタンを表示
        ui->searchBox->setVisible(false);
        backButton->setVisible(true);
    } else {
        // 検索モード：searchBox を表示、Back ボタンを非表示
        ui->searchBox->setVisible(true);
        backButton->setVisible(false);
    }
}

void MainWindow::onRunClicked() {
    QString code = ui->codeEdit->toPlainText();

    QString tempDir = QDir::tempPath();
    QString tempCpp = tempDir + "/temp.cpp";
    QString tempExe = tempDir + "/temp.exe";

    QFile file(tempCpp);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        ui->outputResult->setPlainText("Error: Cannot write temp.cpp");
        return;
    }
    file.write(code.toUtf8());
    file.close();

    QProcess compile;
    compile.setWorkingDirectory(tempDir);

    compile.start(
        "C:/Qt/Tools/mingw1310_64/bin/g++.exe",
        { tempCpp, "-o", tempExe }
        );

    if (!compile.waitForFinished(8000)) {
        ui->outputResult->setPlainText("Compile timeout or failure.");
        return;
    }

    QString stderrCompile = compile.readAllStandardError();
    if (!stderrCompile.isEmpty()) {
        ui->outputResult->setPlainText("Compile Error:\n" + stderrCompile);
        return;
    }

    QProcess run;
    run.setWorkingDirectory(tempDir);

    run.start(tempExe);

    if (!run.waitForFinished(8000)) {
        ui->outputResult->setPlainText("Run timeout.");
        return;
    }

    QString output = run.readAllStandardOutput();
    QString errors = run.readAllStandardError();

    if (!output.isEmpty() || !errors.isEmpty()) {
        ui->outputResult->setPlainText(output + errors);
    } else {
        ui->outputResult->setPlainText("(No output)");
    }
}

void MainWindow::setupMenuBar() {
    QMenu *fileMenu = menuBar()->addMenu("&File");

    QAction *newAction = fileMenu->addAction("&New Problem");
    newAction->setShortcut(Qt::CTRL | Qt::Key_N);
    connect(newAction, &QAction::triggered, this, &MainWindow::onNewProblem);

    QAction *deleteAction = fileMenu->addAction("&Delete Problem");
    deleteAction->setShortcut(Qt::CTRL | Qt::Key_D);
    connect(deleteAction, &QAction::triggered, this, &MainWindow::onDeleteProblem);

    fileMenu->addSeparator();

    QAction *saveAllAction = fileMenu->addAction("Save &All");
    saveAllAction->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S));
    connect(saveAllAction, &QAction::triggered, this, &MainWindow::onSaveAll);

    fileMenu->addSeparator();

    QAction *exitAction = fileMenu->addAction("E&xit");
    exitAction->setShortcut(Qt::CTRL | Qt::Key_Q);
    connect(exitAction, &QAction::triggered, this, &MainWindow::onExit);

    QMenu *runMenu = menuBar()->addMenu("&Run");

    QAction *runAction = runMenu->addAction("&Run Code");
    runAction->setShortcut(Qt::Key_F5);
    connect(runAction, &QAction::triggered, this, [this]() {
        onRunClicked();
    });

    runMenu->addSeparator();

    QAction *settingsAction = runMenu->addAction("&Settings");
    settingsAction->setShortcut(Qt::CTRL | Qt::Key_Comma);
    connect(settingsAction, &QAction::triggered, this, &MainWindow::onOpenSettings);

    QMenu *helpMenu = menuBar()->addMenu("&Help");

    QAction *aboutAction = helpMenu->addAction("&About");
    connect(aboutAction, &QAction::triggered, this, &MainWindow::onAbout);
}

void MainWindow::onNewProblem() {
    qDebug() << "New Problem clicked";
}

void MainWindow::onDeleteProblem() {
    qDebug() << "Delete Problem clicked";
}

void MainWindow::onSaveCurrent() {
    qDebug() << "Save Current clicked";
}

void MainWindow::onSaveAll() {
    qDebug() << "Save All clicked";
}

void MainWindow::onExit() {
    close();
}

void MainWindow::onRunCode() {
    qDebug() << "Run Code clicked";
}

void MainWindow::onOpenSettings() {
    qDebug() << "Settings clicked";
}

void MainWindow::onAbout() {
    QMessageBox::about(this, "About cppcoach",
                       "cppcoach - Competitive Programming Coach\n\nVersion 1.0");
}

void MainWindow::setupContextMenu() {
    ui->tabWidget->setContextMenuPolicy(Qt::CustomContextMenu);

    connect(ui->tabWidget, &QWidget::customContextMenuRequested, this,
            [this](const QPoint &pos) {
                QMenu contextMenu;

                contextMenu.addAction("&New Problem", this, &MainWindow::onNewProblem);
                contextMenu.addAction("&Delete Problem", this, &MainWindow::onDeleteProblem);
                contextMenu.addSeparator();
                contextMenu.addAction("&Save Current", this, &MainWindow::onSaveCurrent);
                contextMenu.addAction("Save &All", this, &MainWindow::onSaveAll);
                contextMenu.addSeparator();
                contextMenu.addAction("&Run Code", this, &MainWindow::onRunCode);
                contextMenu.addAction("&Settings", this, &MainWindow::onOpenSettings);

                contextMenu.exec(ui->tabWidget->mapToGlobal(pos));
            });
}

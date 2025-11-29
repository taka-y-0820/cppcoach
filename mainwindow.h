#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPushButton>
#include "ProblemDatabase.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onRunClicked();
    void onNewProblem();
    void onDeleteProblem();
    void onSaveCurrent();
    void onSaveAll();
    void onExit();
    void onRunCode();
    void onOpenSettings();
    void onAbout();
    void onProblemWidgetModeChanged(bool isDetailMode);

private:
    Ui::MainWindow *ui;

    QStringList m_allProblems;
    QString m_currentProblem;
    void setupMenuBar();
    void setupContextMenu();

    ProblemDatabase problemDb;
    QPushButton *backButton;
};


#endif // MAINWINDOW_H

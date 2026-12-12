#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "IBackend.h"

class QStackedWidget;
class QPushButton;
class VirtualKeyboard;
class LineEditClickFilter;
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
//    MainWindow(QWidget *parent = nullptr);
//    ~MainWindow();
    explicit MainWindow(IBackend *backend, QWidget *parent = nullptr);


private:
    void switchPage(int idx);
    QList<QPushButton*> m_navs;
    QWidget *m_navBar;
    VirtualKeyboard *m_globalKb = nullptr;
    LineEditClickFilter *m_kbFilter = nullptr;
    QStackedWidget *m_stack = nullptr;
    QWidget *m_centralRoot = nullptr;


protected:
    void resizeEvent(QResizeEvent *event) override;
};
#endif // MAINWINDOW_H

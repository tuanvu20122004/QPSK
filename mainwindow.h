#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

#include "interface.h"
#include "uartmonitor.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    Interface *ui;
    UartMonitor *uart;

    void setupConnections();
    void refreshPorts();

    void handleConnection();
    void handleToggle(QPushButton *button, bool checked);
    bool sendControlPacket();
};

#endif

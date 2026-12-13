#include "mainwindow.h"

#include <QPushButton>
#include <QComboBox>
#include <QSignalBlocker>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    ui = new Interface(this);
    uart = new UartMonitor(this);

    setCentralWidget(ui);

    setWindowTitle("UART Control Panel");
    resize(1100, 720);

    setupConnections();
    refreshPorts();

    ui->addLog("Chương trình đã khởi động.");
}

void MainWindow::setupConnections()
{
    connect(ui->btnRefresh, &QPushButton::clicked,
            this, &MainWindow::refreshPorts);

    connect(ui->btnConnect, &QPushButton::clicked,
            this, &MainWindow::handleConnection);

    connect(ui->btnControl, &QPushButton::toggled,
            this, [this](bool state) {
                handleToggle(ui->btnControl, state);
                ui->updateControl(ui->btnControl->isChecked());
            });

    connect(ui->btnPulse, &QPushButton::toggled,
            this, [this](bool state) {
                handleToggle(ui->btnPulse, state);
                ui->updatePulse(ui->btnPulse->isChecked());
            });

    connect(ui, &Interface::sliderValueChanged,
            this, [this] { sendControlPacket(); });

    for (auto *button : ui->commandButtons)
        connect(button, &QPushButton::toggled, this, [this, button](bool state) {
            handleToggle(button, state);
        });

    connect(uart, &UartMonitor::connectionChanged,
            ui, &Interface::setConnected);

    connect(uart, &UartMonitor::message,
            ui, &Interface::addLog);

    connect(uart, &UartMonitor::dataReceived,
            this, [this](const QByteArray &data)
            {
                ui->addLog(
                    "RX HEX: " +
                    QString::fromLatin1(data.toHex(' ').toUpper())
                    );
            });
}

void MainWindow::refreshPorts()
{
    ui->setPorts(uart->availablePorts());
}

void MainWindow::handleConnection()
{
    if (uart->isOpen())
    {
        uart->closePort();
    }
    else
    {
        uart->openPort(
            ui->Port->currentText(),
            ui->Baud->currentText().toInt()
            );
    }
}

void MainWindow::handleToggle(QPushButton *button, bool checked)
{
    if (sendControlPacket())
        return;

    const QSignalBlocker blocker(button);
    button->setChecked(!checked);
}

bool MainWindow::sendControlPacket()
{
    if (!uart->isOpen())
        return false;

    const PacketProtocol::EnableStates states{
        ui->btnPulse->isChecked(),// Bit 7: Xung hỏi
        ui->btnControl->isChecked(),// Bit 6: Lệnh điều khiển
        ui->commandButtons[0]->isChecked(),// Bit 5: k3_1
        ui->commandButtons[2]->isChecked(),// Bit 4: k6_1
        ui->commandButtons[1]->isChecked(),// Bit 3: k3_2
        ui->commandButtons[3]->isChecked()// Bit 2: k6_2
    };
    const auto packet = PacketProtocol::encode(states, ui->sliderValues());
    return uart->sendData(QByteArray(reinterpret_cast<const char *>(packet.data()),
                                     static_cast<int>(packet.size())));
}

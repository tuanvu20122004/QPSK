#ifndef UARTMONITOR_H
#define UARTMONITOR_H

#include <QObject>
#include <QSerialPort>
#include <QStringList>
#include <QByteArray>
#include <QQueue>

class UartMonitor : public QObject
{
    Q_OBJECT

public:
    explicit UartMonitor(QObject *parent = nullptr);

    QStringList availablePorts() const;

    bool openPort(const QString &portName,
                  qint32 baudRate);

    void closePort();

    bool isOpen() const;
    bool sendData(const QByteArray &data);

signals:
    void dataReceived(const QByteArray &data);
    void connectionChanged(bool connected);
    void message(const QString &text);

private:
    QSerialPort *serial;
    QQueue<QByteArray> txQueue;
    QByteArray currentTx;
    qint64 txSubmitted = 0;
    qint64 txWritten = 0;
    bool closing = false;

    void readData();
    void startNextTransmission();
    void submitRemaining();
    void handleBytesWritten(qint64 count);
};

#endif

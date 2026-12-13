#include "uartmonitor.h"
#include <QSerialPortInfo>

namespace {
// Không in ký tự điều khiển/NUL của dữ liệu nhị phân ra nhật ký.
QString describeData(const QByteArray &data)
{
    const QString hex = QString::fromLatin1(data.toHex(' ').toUpper());
    for (unsigned char byte : data)
    {
        if (byte < 0x20 || byte > 0x7e)
            return "HEX: " + hex;
    }
    return QString::fromLatin1(data) + " (HEX: " + hex + ")";
}
} // namespace

UartMonitor::UartMonitor(QObject *parent)
    : QObject(parent)
{
    serial = new QSerialPort(this);

    connect(serial, &QSerialPort::readyRead,
            this, &UartMonitor::readData);

    connect(serial, &QSerialPort::bytesWritten,
            this, &UartMonitor::handleBytesWritten);

    connect(serial, &QSerialPort::errorOccurred,
            this, [this](QSerialPort::SerialPortError error)
            {
                if (error == QSerialPort::ResourceError ||
                    error == QSerialPort::WriteError)
                {
                    emit message(serial->errorString());
                    closePort();
                }
            });
}

QStringList UartMonitor::availablePorts() const
{
    QStringList ports;

    for (const QSerialPortInfo &info :
         QSerialPortInfo::availablePorts())
    {
        ports.append(info.portName());
    }

    return ports;
}

bool UartMonitor::openPort(const QString &portName,
                           qint32 baudRate)
{
    if (serial->isOpen())
        return true;

    if (portName.isEmpty())
    {
        emit message("Chưa chọn cổng COM.");
        return false;
    }

    serial->setPortName(portName);
    serial->setBaudRate(baudRate);

    serial->setDataBits(QSerialPort::Data8);
    serial->setParity(QSerialPort::NoParity);
    serial->setStopBits(QSerialPort::OneStop);
    serial->setFlowControl(QSerialPort::NoFlowControl);

    if (!serial->open(QIODevice::ReadWrite))
    {
        emit message("Lỗi: " + serial->errorString());
        return false;
    }

    emit connectionChanged(true);

    emit message("Đã kết nối " + portName
                 + " - Baud: "
                 + QString::number(baudRate));

    return true;
}

void UartMonitor::closePort()
{
    if (closing)
        return;

    closing = true;
    const bool hasPending = !txQueue.isEmpty() || !currentTx.isEmpty();
    txQueue.clear();
    currentTx.clear();
    txSubmitted = 0;
    txWritten = 0;

    if (serial->isOpen())
        serial->close();

    if (hasPending)
        emit message("Đã hủy dữ liệu TX chưa hoàn tất.");

    emit connectionChanged(false);
    emit message("Đã ngắt kết nối UART.");
    closing = false;
}

bool UartMonitor::isOpen() const
{
    return serial->isOpen();
}

bool UartMonitor::sendData(const QByteArray &data)
{
    if (!serial->isOpen())
    {
        emit message("Không thể gửi: UART chưa kết nối.");
        return false;
    }

    if (data.isEmpty())
        return false;

    txQueue.enqueue(data);
    emit message("QUEUE: " + describeData(data)
                 + " (" + QString::number(data.size()) + " byte)");
    startNextTransmission();
    return serial->isOpen();
}

void UartMonitor::startNextTransmission()
{
    if (!serial->isOpen() || !currentTx.isEmpty() || txQueue.isEmpty())
        return;

    currentTx = txQueue.dequeue();
    txSubmitted = 0;
    txWritten = 0;
    submitRemaining();
}

void UartMonitor::submitRemaining()
{
    if (!serial->isOpen() || currentTx.isEmpty() ||
        txSubmitted != txWritten)
        return;

    // Nếu write() chỉ nhận một phần, đợi phần đó được ghi trước
    // khi gửi tiếp phần còn lại của cùng một chuỗi.
    const qint64 remaining = currentTx.size() - txSubmitted;
    if (remaining <= 0)
        return;

    const qint64 accepted = serial->write(
        currentTx.constData() + txSubmitted, remaining);

    // errorOccurred có thể đã đóng cổng trong lúc write().
    if (!serial->isOpen())
        return;

    if (accepted <= 0)
    {
        emit message("Lỗi gửi UART: " + serial->errorString());
        closePort();
        return;
    }

    txSubmitted += accepted;
}

void UartMonitor::handleBytesWritten(qint64 count)
{
    if (currentTx.isEmpty() || count <= 0)
        return;

    txWritten += count;

    if (txWritten < txSubmitted)
        return;

    if (txWritten >= currentTx.size())
    {
        const QByteArray completed = currentTx;
        currentTx.clear();
        txSubmitted = 0;
        txWritten = 0;

        emit message("TX: " + describeData(completed)
                     + " - đã ghi xong");

        startNextTransmission();
    }
    else
    {
        // Chưa hết dữ liệu của lệnh hiện tại: gửi phần còn lại.
        submitRemaining();
    }
}

void UartMonitor::readData()
{
    QByteArray data = serial->readAll();

    if (!data.isEmpty())
        emit dataReceived(data);
}

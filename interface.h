#ifndef INTERFACE_H
#define INTERFACE_H
#include <QWidget>
#include <QStringList>
#include "packetprotocol.h"
class QPushButton;
class QComboBox;
class QLabel;
class QPlainTextEdit;
class QSlider;

class Interface : public QWidget
{
    Q_OBJECT

public:
    explicit Interface(QWidget *parent = nullptr);

    QComboBox *Port;
    QComboBox *Baud;
    std::array<QPushButton *, 4> commandButtons{};
    QPushButton *btnRefresh;
    QPushButton *btnConnect;

    QPushButton *btnControl;
    QPushButton *btnPulse;

    QLabel *lblConnection;

    QPlainTextEdit *logBox;
    void setPorts(const QStringList &ports);
    void setConnected(bool connected);
    void updateControl(bool state);
    void updatePulse(bool state);
    PacketProtocol::ChannelValues sliderValues() const;

    void addLog(const QString &text);

signals:
    void sliderValueChanged();

private:
    std::array<QSlider *, 4> valueSliders{};
    void setupUI();
    void setupStyle();
};

#endif

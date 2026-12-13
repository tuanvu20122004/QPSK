#include "interface.h"

#include <QPushButton>
#include <QComboBox>
#include <QLabel>
#include <QPlainTextEdit>
#include <QGroupBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QDateTime>
#include <QSlider>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QStyle>
#include <QStyleOptionSlider>

namespace {

// Thanh trượt hỗ trợ bấm trực tiếp và kéo bằng chuột trái.
class ClickSlider final : public QSlider
{
public:
    explicit ClickSlider(QWidget *parent = nullptr)
        : QSlider(Qt::Horizontal, parent)
    {
        setRange(PacketProtocol::minValue / PacketProtocol::valueStep,
                 PacketProtocol::maxValue / PacketProtocol::valueStep);
        setValue(0);
        setSingleStep(1);
        setPageStep(1);
        setTickInterval(1);
        setTickPosition(QSlider::TicksBelow);
        setTracking(true);
        setFocusPolicy(Qt::NoFocus);
        setMinimumHeight(28);
    }

protected:
    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() != Qt::LeftButton)
        {
            event->ignore();
            return;
        }

        dragging = true;
        setSliderDown(true);
        updateFromMouse(event);
        event->accept();
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        if (!dragging || !(event->buttons() & Qt::LeftButton))
        {
            dragging = false;
            setSliderDown(false);
            event->ignore();
            return;
        }
        updateFromMouse(event);
        event->accept();
    }

    void mouseReleaseEvent(QMouseEvent *event) override
    {
        if (event->button() != Qt::LeftButton || !dragging)
        {
            event->ignore();
            return;
        }
        updateFromMouse(event);
        dragging = false;
        setSliderDown(false);
        event->accept();
    }

    void wheelEvent(QWheelEvent *event) override { event->ignore(); }

private:
    bool dragging = false;

    void updateFromMouse(QMouseEvent *event)
    {
        QStyleOptionSlider option;
        initStyleOption(&option);

        const QRect groove = style()->subControlRect(
            QStyle::CC_Slider, &option, QStyle::SC_SliderGroove, this);
        const QRect handle = style()->subControlRect(
            QStyle::CC_Slider, &option, QStyle::SC_SliderHandle, this);

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        const int x = qRound(event->position().x());
#else
        const int x = event->pos().x();
#endif

        const int span = qMax(1, groove.width() - handle.width());
        const int pos = qBound(0, x - groove.left() - handle.width() / 2, span);
        setValue(QStyle::sliderValueFromPosition(
            minimum(), maximum(), pos, span, option.upsideDown));
    }
};

} // namespace

Interface::Interface(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    setupStyle();
}

void Interface::setupUI()
{
    auto *mainLayout = new QVBoxLayout(this);

    // Tiêu đề

    auto *title = new QLabel("PHẦN MỀM KIỂM TRA");

    title->setObjectName("title");
    title->setAlignment(Qt::AlignCenter);

    mainLayout->addWidget(title);

    // Khu vực kết nối UART

    auto *connectionGroup = new QGroupBox;
    auto *connectionLayout = new QHBoxLayout(connectionGroup);

    Port = new QComboBox;

    Baud = new QComboBox;
    Baud->addItems({
        "9600",
        "19200",
        "38400",
        "57600",
        "115200"
    });

    Baud->setCurrentText("115200");

    btnRefresh = new QPushButton("Làm mới");
    btnConnect = new QPushButton("Kết nối");

    lblConnection = new QLabel;

    connectionLayout->addWidget(new QLabel("COM:"));
    connectionLayout->addWidget(Port);
    connectionLayout->addWidget(btnRefresh);

    connectionLayout->addWidget(new QLabel("Baud:"));
    connectionLayout->addWidget(Baud);
    connectionLayout->addWidget(btnConnect);
    connectionLayout->addWidget(lblConnection);

    mainLayout->addWidget(connectionGroup);

    // Khu vực điều khiển mô phỏng

    auto *controlGroup = new QGroupBox;
    auto *controlLayout = new QHBoxLayout(controlGroup);

    btnControl = new QPushButton;
    btnPulse = new QPushButton;

    btnControl->setCheckable(true);
    btnPulse->setCheckable(true);

    btnControl->setMinimumHeight(120);
    btnPulse->setMinimumHeight(120);

    controlLayout->addWidget(btnControl);
    controlLayout->addWidget(btnPulse);

    mainLayout->addWidget(controlGroup);

    // Thứ tự nút tương ứng các bit 5 đến 2 trong byte ENABLE.
    auto *commandGroup = new QGroupBox;
    auto *commandLayout = new QGridLayout;
    commandGroup->setLayout(commandLayout);
    const QStringList commands = {
        "k3_1", "k3_2", "k6_1", "k6_2"
    };

    for (int i = 0; i < commands.size(); ++i)
    {
        auto *button = new QPushButton(commands.at(i), commandGroup);
        button->setCheckable(true);
        commandButtons[i] = button;
        commandLayout->addWidget(button, i / 4, i % 4);
    }

    mainLayout->addWidget(commandGroup);

    // Khu vực gửi giá trị thanh trượt qua UART.
    auto *sliderGroup = new QGroupBox;
    auto *sliderLayout = new QGridLayout;
    sliderGroup->setLayout(sliderLayout);
    const QStringList channels = {
        "K1_1", "K1_2", "K2_1", "K2_2"
    };

    auto *demoLabel = new QLabel(
        "GIÁ TRỊ KÊNH (-100 đến +100, bước 10)", sliderGroup);
    demoLabel->setStyleSheet("color: #94a3b8; font-size: 12px;");
    sliderLayout->addWidget(demoLabel, 0, 0, 1, 6);

    for (int i = 0; i < static_cast<int>(channels.size()); ++i)
    {
        const QString name = channels.at(i);
        auto *nameLabel = new QLabel(name, sliderGroup);
        auto *slider = new ClickSlider(sliderGroup);
        slider->setObjectName(name);
        valueSliders[i] = slider;
        auto *valueLabel = new QLabel("0", sliderGroup);
        valueLabel->setMinimumWidth(48);
        valueLabel->setAlignment(Qt::AlignCenter);
        valueLabel->setStyleSheet(
            "background: #1e293b; color: #38bdf8; "
            "border-radius: 4px; padding: 4px; font-weight: bold;");

        const int row = 1 + i / 2;
        const int col = (i % 2) * 3;
        sliderLayout->addWidget(nameLabel, row, col);
        sliderLayout->addWidget(slider, row, col + 1);
        sliderLayout->addWidget(valueLabel, row, col + 2);

        connect(slider, &QSlider::valueChanged, this,
                [this, valueLabel](int step)
                {
                    valueLabel->setNum(step * PacketProtocol::valueStep);
                    emit sliderValueChanged();
                });
    }

    sliderLayout->setColumnStretch(1, 1);
    sliderLayout->setColumnStretch(4, 1);
    mainLayout->addWidget(sliderGroup);

    // Nhật ký UART

    auto *logGroup = new QGroupBox;
    auto *logLayout = new QVBoxLayout(logGroup);

    logBox = new QPlainTextEdit;
    logBox->setReadOnly(true);
    logBox->setMaximumBlockCount(2000);

    auto *btnClear = new QPushButton("Xóa nhật ký");

    logLayout->addWidget(logBox);
    logLayout->addWidget(btnClear);

    mainLayout->addWidget(logGroup, 1);

    connect(btnClear, &QPushButton::clicked,
            logBox, &QPlainTextEdit::clear);

    setConnected(false);
    updateControl(false);
    updatePulse(false);
}

void Interface::setupStyle()
{
    setStyleSheet(R"(

        QWidget {
            background-color: #0f172a;
            color: #e2e8f0;
            font-size: 14px;
        }

        QLabel#title {
            font-size: 28px;
            font-weight: bold;
            color: #38bdf8;
            padding: 15px;
        }

        QGroupBox {
            border: 1px solid #475569;
            border-radius: 8px;
            margin-top: 0px;
            padding: 15px;
            font-weight: bold;
        }

        QPushButton {
            background-color: #334155;
            border: none;
            border-radius: 8px;
            padding: 12px;
            font-weight: bold;
        }

        QPushButton:hover {
            background-color: #475569;
        }

        QPushButton:checked {
            background-color: #16a34a;
            color: white;
        }

        QPushButton:disabled {
            color: #64748b;
            background-color: #1e293b;
        }

        QComboBox, QPlainTextEdit {
            background-color: #1e293b;
            border: 1px solid #475569;
            border-radius: 5px;
            padding: 6px;
        }

    )");
}

void Interface::setPorts(const QStringList &ports)
{
    QString current = Port->currentText();

    Port->clear();
    Port->addItems(ports);

    int index = Port->findText(current);

    if (index >= 0)
        Port->setCurrentIndex(index);
}

void Interface::setConnected(bool connected)
{
    btnConnect->setText(
        connected ? "Ngắt kết nối" : "Kết nối"
        );

    lblConnection->setText(
        connected ? "● Đã kết nối" : "● Chưa kết nối"
        );

    lblConnection->setStyleSheet(
        connected ? "color: #22c55e;"
                  : "color: #ef4444;"
        );

    Port->setEnabled(!connected);
    Baud->setEnabled(!connected);
    btnRefresh->setEnabled(!connected);
    btnControl->setEnabled(connected);
    btnPulse->setEnabled(connected);
    for (auto *button : commandButtons)
        button->setEnabled(connected);
    for (auto *slider : valueSliders)
        slider->setEnabled(connected);
}

void Interface::updateControl(bool state)
{
    btnControl->setText(
        state ? "LỆNH ĐIỀU KHIỂN\nON"
              : "LỆNH ĐIỀU KHIỂN\nOFF"
        );
}

void Interface::updatePulse(bool state)
{
    btnPulse->setText(
        state ? "XUNG HỎI\nON"
              : "XUNG HỎI\nOFF"
        );
}

void Interface::addLog(const QString &text)
{
    QString time = QDateTime::currentDateTime()
    .toString("HH:mm:ss.zzz");

    logBox->appendPlainText(
        "[" + time + "] " + text
        );
}
PacketProtocol::ChannelValues Interface::sliderValues() const
{
    PacketProtocol::ChannelValues values{};
    for (std::size_t i = 0; i < valueSliders.size(); ++i)
        values[i] = static_cast<std::int8_t>(valueSliders[i]->value() * PacketProtocol::valueStep);
    return values;
}

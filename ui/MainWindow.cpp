#include "MainWindow.hpp"
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>
#include <exception>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("ProCalc v0.2.0");
    resize(520, 210);

    auto* central = new QWidget(this);
    auto* mainLayout = new QVBoxLayout(central);

    auto* topRow = new QHBoxLayout();
    input_ = new QLineEdit(central);
    input_->setPlaceholderText("Example: sin(30) + 2(3+4) - 5! / 60   or   x = 12");

    modeButton_ = new QPushButton("DEG", central);
    modeButton_->setCheckable(true);
    modeButton_->setFixedWidth(70);

    topRow->addWidget(input_);
    topRow->addWidget(modeButton_);

    auto* calcButton = new QPushButton("Calculate", central);

    result_ = new QLabel("Result: —", central);
    QFont resultFont = result_->font();
    resultFont.setPointSize(14);
    resultFont.setBold(true);
    result_->setFont(resultFont);

    auto* hint = new QLabel("Constants: pi, e, tau, ans | Functions: sin, cos, tan, sqrt, ln, log, log2, abs, pow, hypot, min, max", central);
    hint->setWordWrap(true);

    mainLayout->addLayout(topRow);
    mainLayout->addWidget(calcButton);
    mainLayout->addWidget(result_);
    mainLayout->addWidget(hint);
    setCentralWidget(central);

    connect(calcButton, &QPushButton::clicked, this, &MainWindow::onCalculate);
    connect(input_, &QLineEdit::returnPressed, this, &MainWindow::onCalculate);
    connect(modeButton_, &QPushButton::toggled, this, [this](bool isRad) {
        engine_.setAngleMode(isRad ? procalc::AngleMode::Rad : procalc::AngleMode::Deg);
        modeButton_->setText(isRad ? "RAD" : "DEG");
    });
}

void MainWindow::onCalculate() {
    const QString text = input_->text().trimmed();
    if (text.isEmpty()) {
        return;
    }
    try {
        const double value = engine_.evaluate(text.toStdString());
        result_->setText(QString("Result: %1").arg(value, 0, 'g', 15));
    } catch (const std::exception& e) {
        result_->setText(QString("Error: %1").arg(e.what()));
    }
}
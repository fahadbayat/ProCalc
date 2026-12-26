#pragma once
#include <QMainWindow>
#include "core/Engine.hpp"

class QLineEdit;
class QLabel;
class QPushButton;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void onCalculate();

private:
    QLineEdit* input_ = nullptr;
    QLabel* result_ = nullptr;
    QPushButton* modeButton_ = nullptr;
    procalc::Engine engine_;
};
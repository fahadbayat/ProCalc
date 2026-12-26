#pragma once
#include <QWidget>
#include <array>

class PlotCanvas;
class QCheckBox;
class QEvent;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

class GraphWidget : public QWidget {
    Q_OBJECT

public:
    explicit GraphWidget(QWidget* parent = nullptr);

    void focusInput();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    void onPlotAll();
    void onClearAll();
    void onApplyBounds();
    void onResetView();
    void onSavePng();
    void onGenerateTable();

private:
    static constexpr int kCurveCount = 4;

    void plotSlot(int index);
    void syncBoundsInputs();
    void applyPreset(const QString& expr);
    void updateCursorReadout(double x, double y, bool inside);
    QPushButton* makeButton(const QString& label, const QString& role);

    PlotCanvas* canvas_ = nullptr;
    QPushButton* modeButton_ = nullptr;
    QPushButton* gridButton_ = nullptr;
    QPushButton* traceButton_ = nullptr;
    QLineEdit* xMinEdit_ = nullptr;
    QLineEdit* xMaxEdit_ = nullptr;
    QLineEdit* yMinEdit_ = nullptr;
    QLineEdit* yMaxEdit_ = nullptr;
    QLabel* cursorLabel_ = nullptr;

    std::array<QCheckBox*, kCurveCount> visChecks_{};
    std::array<QLineEdit*, kCurveCount> exprEdits_{};
    std::array<QLabel*, kCurveCount> errorLabels_{};

    QLineEdit* tableFromEdit_ = nullptr;
    QLineEdit* tableToEdit_ = nullptr;
    QLineEdit* tableStepEdit_ = nullptr;
    QTableWidget* tableWidget_ = nullptr;

    int activeSlot_ = 0;
};
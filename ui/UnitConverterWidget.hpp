#pragma once
#include <QWidget>

class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPushButton;
class QSpinBox;
class QTableWidget;

class UnitConverterWidget : public QWidget {
    Q_OBJECT

public:
    explicit UnitConverterWidget(QWidget* parent = nullptr);

    void focusInput();

private slots:
    void onCategoryChanged(int index);
    void onSwapUnits();
    void onConvertAndLog();
    void onCopyResult();
    void onClearInput();
    void onClearHistory();
    void onHistoryItemClicked(QListWidgetItem* item);
    void onTableRowClicked(int row, int column);

private:
    void populateUnits(int categoryIndex);
    void recalculate(bool recordHistory);
    void refreshAllUnitsTable(int categoryIndex, int fromIndex, double inputValue, int precision);
    void setResultDisplay(const QString& text, bool isError);
    QPushButton* makeButton(const QString& label, const QString& role);

    QComboBox* categoryCombo_ = nullptr;
    QComboBox* fromCombo_ = nullptr;
    QComboBox* toCombo_ = nullptr;
    QSpinBox* precisionSpin_ = nullptr;

    QLineEdit* inputEdit_ = nullptr;
    QLabel* relationLabel_ = nullptr;
    QLabel* resultLabel_ = nullptr;
    QPushButton* copyButton_ = nullptr;

    QTableWidget* allUnitsTable_ = nullptr;
    QListWidget* historyList_ = nullptr;

    QString lastResultText_;
    bool hasResult_ = false;
};
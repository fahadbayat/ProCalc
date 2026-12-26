#pragma once
#include <QWidget>
#include "core/MatrixEngine.hpp"

class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPushButton;
class QSpinBox;
class QStackedWidget;
class QTableWidget;

class MatrixWidget : public QWidget {
    Q_OBJECT

public:
    explicit MatrixWidget(QWidget* parent = nullptr);

private slots:
    void onResizeA();
    void onResizeB();
    void onIdentityA();
    void onIdentityB();
    void onSwapMatrices();
    void onClearAll();
    void onUseResultAsA();
    void onCopyResult();
    void onHistoryItemClicked(QListWidgetItem* item);
    void onClearHistory();

private:
    QTableWidget* createMatrixTable(int rows, int cols, bool editable);
    QSpinBox* createDimSpinBox(int defaultValue);
    QPushButton* makeButton(const QString& label, const QString& role);

    void resizeTable(QTableWidget* table, int rows, int cols);
    procalc::Matrix readMatrix(const QTableWidget* table, const QString& label) const;
    void writeMatrix(QTableWidget* table, const procalc::Matrix& m);
    double readScalar() const;

    void showMatrixResult(const QString& opLabel, const procalc::Matrix& result);
    void showScalarResult(const QString& opLabel, const QString& valueText);
    void showError(const QString& opLabel, const QString& message);
    void addHistoryEntry(const QString& opLabel, const QString& formattedResult);

    template <typename Fn>
    void runMatrixOp(const QString& opLabel, Fn&& fn);

    template <typename Fn>
    void runScalarOp(const QString& opLabel, Fn&& fn);

    QSpinBox* aRowsSpin_ = nullptr;
    QSpinBox* aColsSpin_ = nullptr;
    QSpinBox* bRowsSpin_ = nullptr;
    QSpinBox* bColsSpin_ = nullptr;
    QTableWidget* aTable_ = nullptr;
    QTableWidget* bTable_ = nullptr;
    QLineEdit* scalarInput_ = nullptr;

    QLabel* resultPreview_ = nullptr;
    QStackedWidget* resultStack_ = nullptr;
    QLabel* scalarResultLabel_ = nullptr;
    QTableWidget* resultTable_ = nullptr;
    QPushButton* useAsAButton_ = nullptr;
    QPushButton* copyButton_ = nullptr;
    QListWidget* historyList_ = nullptr;

    procalc::Matrix lastMatrixResult_;
    bool hasMatrixResult_ = false;
    QString lastResultText_;
    bool hasResult_ = false;
};
#pragma once
#include <QMainWindow>
#include <QStringList>
#include <array>
#include "core/Engine.hpp"

class ComplexWidget;
class GraphWidget;
class MatrixWidget;
class ProgrammerWidget;
class UnitConverterWidget;
class QCloseEvent;
class QEvent;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPushButton;
class QStackedWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void closeEvent(QCloseEvent* event) override;

private slots:
    void onCalculate();
    void onHistoryItemClicked(QListWidgetItem* item);
    void onVariableItemClicked(QListWidgetItem* item);
    void onCopyResult();
    void onClearAll();
    void onClearInput();
    void onBackspace();
    void onToggleSign();
    void onClearHistory();
    void onClearVariables();
    void showAboutDialog();

private:
    void applyTheme();
    void switchMode(int index);
    void loadSettings();
    void saveSettings();
    void insertText(const QString& text);
    void wrapOrInsertFunction(const QString& funcName);
    void refreshVariables();
    void setResultDisplay(const QString& text, bool isError);
    void updateAnsButton();

    QPushButton* makeButton(const QString& label, const QString& role);

    QStackedWidget* modeStack_ = nullptr;
    std::array<QPushButton*, 6> modeButtons_{};
    ProgrammerWidget* programmerWidget_ = nullptr;
    MatrixWidget* matrixWidget_ = nullptr;
    ComplexWidget* complexWidget_ = nullptr;
    GraphWidget* graphWidget_ = nullptr;
    UnitConverterWidget* unitConverterWidget_ = nullptr;

    QLineEdit* input_ = nullptr;
    QLabel* exprPreview_ = nullptr;
    QLabel* result_ = nullptr;
    QPushButton* modeButton_ = nullptr;
    QPushButton* ansButton_ = nullptr;
    QPushButton* copyButton_ = nullptr;
    QListWidget* historyList_ = nullptr;
    QListWidget* varsList_ = nullptr;

    QStringList exprHistory_;
    int historyIndex_ = -1;
    QString lastResultText_;
    bool hasResult_ = false;

    procalc::Engine engine_;
};
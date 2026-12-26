#pragma once
#include <QStringList>
#include <QWidget>
#include <cstdint>
#include <utility>
#include <vector>
#include "core/ProgrammerEngine.hpp"

class QEvent;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPushButton;
class QStackedWidget;

class ProgrammerWidget : public QWidget {
    Q_OBJECT

public:
    explicit ProgrammerWidget(QWidget* parent = nullptr);

    void focusInput();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    void onCalculate();
    void onCycleWordSize();
    void onToggleSigned(bool isSigned);
    void onCopyResult();
    void onClearAll();
    void onClearInput();
    void onBackspace();
    void onToggleSign();
    void onHistoryItemClicked(QListWidgetItem* item);
    void onClearHistory();

private:
    void setActiveBase(procalc::NumberBase base);
    void insertText(const QString& text);
    void refreshBaseDisplays();
    void refreshBitButtons();
    void refreshDigitButtons();
    void setResultDisplay(const QString& text, bool isError);
    QPushButton* makeButton(const QString& label, const QString& role);

    QLineEdit* input_ = nullptr;
    QLabel* exprPreview_ = nullptr;
    QLabel* result_ = nullptr;
    QPushButton* wordSizeButton_ = nullptr;
    QPushButton* signedButton_ = nullptr;
    QPushButton* copyButton_ = nullptr;
    QStackedWidget* inputStack_ = nullptr;
    QListWidget* historyList_ = nullptr;

    QLabel* hexValue_ = nullptr;
    QLabel* decValue_ = nullptr;
    QLabel* octValue_ = nullptr;
    QLabel* binValue_ = nullptr;

    std::vector<std::pair<QPushButton*, int>> digitButtons_;
    std::vector<QPushButton*> bitButtons_;
    QStringList exprHistory_;
    int historyIndex_ = -1;
    QString lastResultText_;
    bool hasResult_ = false;

    procalc::ProgrammerEngine engine_;
};
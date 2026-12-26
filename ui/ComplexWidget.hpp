#pragma once
#include <QStringList>
#include <QWidget>
#include "core/ComplexEngine.hpp"

class QEvent;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPushButton;

class ComplexWidget : public QWidget {
    Q_OBJECT

public:
    explicit ComplexWidget(QWidget* parent = nullptr);

    void focusInput();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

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

private:
    void setActiveFormat(procalc::ComplexFormat fmt);
    void insertText(const QString& text);
    void wrapOrInsertFunction(const QString& funcName);
    void refreshDisplays();
    void refreshVariables();
    void updateAnsButton();
    void setResultDisplay(const QString& text, bool isError);
    QPushButton* makeButton(const QString& label, const QString& role);

    QLineEdit* input_ = nullptr;
    QLabel* exprPreview_ = nullptr;
    QLabel* result_ = nullptr;
    QPushButton* modeButton_ = nullptr;
    QPushButton* ansButton_ = nullptr;
    QPushButton* copyButton_ = nullptr;

    QLabel* rectValue_ = nullptr;
    QLabel* polarValue_ = nullptr;
    QLabel* expValue_ = nullptr;
    QLabel* reValue_ = nullptr;
    QLabel* imValue_ = nullptr;

    QListWidget* historyList_ = nullptr;
    QListWidget* varsList_ = nullptr;

    QStringList exprHistory_;
    int historyIndex_ = -1;
    QString lastResultText_;
    bool hasResult_ = false;
    procalc::ComplexFormat activeFormat_ = procalc::ComplexFormat::Rect;

    procalc::ComplexEngine engine_;
};
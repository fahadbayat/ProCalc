#include "MainWindow.hpp"
#include "ui/ComplexWidget.hpp"
#include "ui/GraphWidget.hpp"
#include "ui/MatrixWidget.hpp"
#include "ui/ProgrammerWidget.hpp"
#include "ui/UnitConverterWidget.hpp"
#include <QButtonGroup>
#include <QClipboard>
#include <QCloseEvent>
#include <QEvent>
#include <QFont>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QShortcut>
#include <QSizePolicy>
#include <QSplitter>
#include <QStackedWidget>
#include <QStyle>
#include <QTabWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>
#include <algorithm>
#include <cstddef>
#include <exception>
#include <utility>
#include <vector>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("ProCalc  v1.0.1");
    resize(1080, 720);
    setMinimumSize(860, 580);

    auto* central = new QWidget(this);
    auto* outerLayout = new QVBoxLayout(central);
    outerLayout->setContentsMargins(14, 10, 14, 14);
    outerLayout->setSpacing(10);

    auto* modeBar = new QHBoxLayout();
    modeBar->setSpacing(6);

    auto* appTitle = new QLabel("ProCalc", central);
    appTitle->setObjectName("appTitle");

    auto* modeGroup = new QButtonGroup(this);
    modeGroup->setExclusive(true);

    const char* modeNames[6] = {"Scientific", "Programmer", "Matrix", "Complex", "Graph", "Units"};
    const char* shortcutKeys[6] = {"Ctrl+1", "Ctrl+2", "Ctrl+3", "Ctrl+4", "Ctrl+5", "Ctrl+6"};

    modeBar->addWidget(appTitle);
    modeBar->addSpacing(12);

    for (int i = 0; i < 6; ++i) {
        auto* btn = makeButton(modeNames[i], "modeTab");
        btn->setCheckable(true);
        btn->setChecked(i == 0);
        btn->setFixedWidth(92);
        btn->setToolTip(QString("%1 (%2)").arg(modeNames[i], shortcutKeys[i]));
        modeGroup->addButton(btn);
        modeBar->addWidget(btn);
        modeButtons_[static_cast<std::size_t>(i)] = btn;
    }

    auto* aboutBtn = makeButton("About", "util");
    aboutBtn->setFixedWidth(68);
    aboutBtn->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    aboutBtn->setToolTip("About ProCalc (F1)");

    modeBar->addStretch(1);
    modeBar->addWidget(aboutBtn);

    modeStack_ = new QStackedWidget(central);

    auto* sciPage = new QSplitter(Qt::Horizontal, modeStack_);

    auto* calcPanel = new QWidget(sciPage);
    calcPanel->setMinimumWidth(420);
    auto* calcLayout = new QVBoxLayout(calcPanel);
    calcLayout->setContentsMargins(0, 0, 10, 0);
    calcLayout->setSpacing(10);

    auto* statusRow = new QHBoxLayout();
    statusRow->setSpacing(8);

    modeButton_ = makeButton("DEG", "util");
    modeButton_->setCheckable(true);
    modeButton_->setFixedWidth(72);

    ansButton_ = makeButton("ANS: 0", "util");
    copyButton_ = makeButton("Copy", "util");
    copyButton_->setFixedWidth(78);

    statusRow->addWidget(modeButton_);
    statusRow->addWidget(ansButton_, 1);
    statusRow->addWidget(copyButton_);

    auto* displayCard = new QWidget(calcPanel);
    displayCard->setObjectName("displayCard");
    auto* displayLayout = new QVBoxLayout(displayCard);
    displayLayout->setContentsMargins(14, 12, 14, 12);
    displayLayout->setSpacing(4);

    exprPreview_ = new QLabel(displayCard);
    exprPreview_->setObjectName("exprPreview");
    exprPreview_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    exprPreview_->setTextInteractionFlags(Qt::TextSelectableByMouse);

    result_ = new QLabel("0", displayCard);
    result_->setObjectName("resultLabel");
    result_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    result_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    result_->setWordWrap(true);

    input_ = new QLineEdit(displayCard);
    input_->setObjectName("exprInput");
    input_->setPlaceholderText("Enter expression (e.g. sin(30) + 2(3+4) or x = 12)");
    input_->installEventFilter(this);

    displayLayout->addWidget(exprPreview_);
    displayLayout->addWidget(result_);
    displayLayout->addSpacing(4);
    displayLayout->addWidget(input_);

    auto* grid = new QGridLayout();
    grid->setSpacing(6);

    struct KeySpec {
        const char* label;
        const char* role;
        const char* value;
        bool isFunc;
    };

    const KeySpec keys[9][5] = {
        {{"sin", "sci", "sin", true}, {"cos", "sci", "cos", true}, {"tan", "sci", "tan", true}, {"(", "sci", "(", false}, {")", "sci", ")", false}},
        {{"asin", "sci", "asin", true}, {"acos", "sci", "acos", true}, {"atan", "sci", "atan", true}, {"sqrt", "sci", "sqrt", true}, {"cbrt", "sci", "cbrt", true}},
        {{"ln", "sci", "ln", true}, {"log", "sci", "log", true}, {"log2", "sci", "log2", true}, {"exp", "sci", "exp", true}, {"abs", "sci", "abs", true}},
        {{"pi", "sci", "pi", false}, {"e", "sci", "e", false}, {"tau", "sci", "tau", false}, {"pow", "sci", "pow", true}, {"hypot", "sci", "hypot", true}},
        {{"x^y", "op", "^", false}, {"CE", "clear", "", false}, {"C", "clear", "", false}, {"<-", "clear", "", false}, {"/", "op", " / ", false}},
        {{"x!", "op", "!", false}, {"7", "num", "7", false}, {"8", "num", "8", false}, {"9", "num", "9", false}, {"*", "op", " * ", false}},
        {{"%", "op", " % ", false}, {"4", "num", "4", false}, {"5", "num", "5", false}, {"6", "num", "6", false}, {"-", "op", " - ", false}},
        {{"x=", "op", "x = ", false}, {"1", "num", "1", false}, {"2", "num", "2", false}, {"3", "num", "3", false}, {"+", "op", " + ", false}},
        {{",", "sci", ", ", false}, {"+/-", "num", "", false}, {"0", "num", "0", false}, {".", "num", ".", false}, {"=", "equals", "", false}}
    };

    for (int r = 0; r < 9; ++r) {
        for (int c = 0; c < 5; ++c) {
            const KeySpec& spec = keys[r][c];
            auto* btn = makeButton(spec.label, spec.role);
            btn->setMinimumHeight(r < 4 ? 34 : 40);
            grid->addWidget(btn, r, c);

            const QString label = QString::fromLatin1(spec.label);
            if (label == "=") {
                connect(btn, &QPushButton::clicked, this, &MainWindow::onCalculate);
            } else if (label == "C") {
                connect(btn, &QPushButton::clicked, this, &MainWindow::onClearAll);
            } else if (label == "CE") {
                connect(btn, &QPushButton::clicked, this, &MainWindow::onClearInput);
            } else if (label == "<-") {
                connect(btn, &QPushButton::clicked, this, &MainWindow::onBackspace);
            } else if (label == "+/-") {
                connect(btn, &QPushButton::clicked, this, &MainWindow::onToggleSign);
            } else if (spec.isFunc) {
                const QString func = QString::fromLatin1(spec.value);
                connect(btn, &QPushButton::clicked, this, [this, func]() {
                    wrapOrInsertFunction(func);
                });
            } else {
                const QString val = QString::fromLatin1(spec.value);
                connect(btn, &QPushButton::clicked, this, [this, val]() {
                    insertText(val);
                });
            }
        }
    }

    calcLayout->addLayout(statusRow);
    calcLayout->addWidget(displayCard);
    calcLayout->addLayout(grid, 1);

    auto* sidePanel = new QWidget(sciPage);
    sidePanel->setMinimumWidth(220);
    auto* sideLayout = new QVBoxLayout(sidePanel);
    sideLayout->setContentsMargins(6, 0, 0, 0);

    auto* tabs = new QTabWidget(sidePanel);

    auto* historyTab = new QWidget(tabs);
    auto* historyLayout = new QVBoxLayout(historyTab);
    historyLayout->setContentsMargins(8, 8, 8, 8);
    historyLayout->setSpacing(8);
    historyList_ = new QListWidget(historyTab);
    auto* clearHistoryBtn = makeButton("Clear History", "util");
    historyLayout->addWidget(historyList_, 1);
    historyLayout->addWidget(clearHistoryBtn);

    auto* varsTab = new QWidget(tabs);
    auto* varsLayout = new QVBoxLayout(varsTab);
    varsLayout->setContentsMargins(8, 8, 8, 8);
    varsLayout->setSpacing(8);
    varsList_ = new QListWidget(varsTab);
    auto* clearVarsBtn = makeButton("Clear Variables", "util");
    varsLayout->addWidget(varsList_, 1);
    varsLayout->addWidget(clearVarsBtn);

    tabs->addTab(historyTab, "History");
    tabs->addTab(varsTab, "Variables");
    sideLayout->addWidget(tabs);

    sciPage->addWidget(calcPanel);
    sciPage->addWidget(sidePanel);
    sciPage->setStretchFactor(0, 3);
    sciPage->setStretchFactor(1, 2);
    sciPage->setSizes({720, 290});

    programmerWidget_ = new ProgrammerWidget(modeStack_);
    matrixWidget_ = new MatrixWidget(modeStack_);
    complexWidget_ = new ComplexWidget(modeStack_);
    graphWidget_ = new GraphWidget(modeStack_);
    unitConverterWidget_ = new UnitConverterWidget(modeStack_);

    modeStack_->addWidget(sciPage);
    modeStack_->addWidget(programmerWidget_);
    modeStack_->addWidget(matrixWidget_);
    modeStack_->addWidget(complexWidget_);
    modeStack_->addWidget(graphWidget_);
    modeStack_->addWidget(unitConverterWidget_);

    outerLayout->addLayout(modeBar);
    outerLayout->addWidget(modeStack_, 1);

    setCentralWidget(central);

    for (int i = 0; i < 6; ++i) {
        connect(modeButtons_[static_cast<std::size_t>(i)], &QPushButton::clicked, this, [this, i]() {
            switchMode(i);
        });
        auto* shortcut = new QShortcut(QKeySequence(QLatin1String(shortcutKeys[i])), this);
        connect(shortcut, &QShortcut::activated, this, [this, i]() {
            switchMode(i);
        });
    }

    auto* aboutShortcut = new QShortcut(QKeySequence(Qt::Key_F1), this);
    connect(aboutShortcut, &QShortcut::activated, this, &MainWindow::showAboutDialog);
    connect(aboutBtn, &QPushButton::clicked, this, &MainWindow::showAboutDialog);

    connect(input_, &QLineEdit::returnPressed, this, &MainWindow::onCalculate);
    connect(modeButton_, &QPushButton::toggled, this, [this](bool isRad) {
        engine_.setAngleMode(isRad ? procalc::AngleMode::Rad : procalc::AngleMode::Deg);
        modeButton_->setText(isRad ? "RAD" : "DEG");
    });
    connect(ansButton_, &QPushButton::clicked, this, [this]() {
        insertText("ans");
    });
    connect(copyButton_, &QPushButton::clicked, this, &MainWindow::onCopyResult);
    connect(historyList_, &QListWidget::itemClicked, this, &MainWindow::onHistoryItemClicked);
    connect(varsList_, &QListWidget::itemClicked, this, &MainWindow::onVariableItemClicked);
    connect(clearHistoryBtn, &QPushButton::clicked, this, &MainWindow::onClearHistory);
    connect(clearVarsBtn, &QPushButton::clicked, this, &MainWindow::onClearVariables);

    applyTheme();
    updateAnsButton();
    loadSettings();
}

bool MainWindow::eventFilter(QObject* watched, QEvent* event) {
    if (watched == input_ && event->type() == QEvent::KeyPress) {
        auto* keyEvent = static_cast<QKeyEvent*>(event);
        if (keyEvent->key() == Qt::Key_Up) {
            if (!exprHistory_.isEmpty()) {
                if (historyIndex_ < static_cast<int>(exprHistory_.size()) - 1) {
                    ++historyIndex_;
                }
                input_->setText(exprHistory_[historyIndex_]);
                input_->setCursorPosition(static_cast<int>(input_->text().size()));
            }
            return true;
        }
        if (keyEvent->key() == Qt::Key_Down) {
            if (historyIndex_ > 0) {
                --historyIndex_;
                input_->setText(exprHistory_[historyIndex_]);
                input_->setCursorPosition(static_cast<int>(input_->text().size()));
            } else if (historyIndex_ == 0) {
                historyIndex_ = -1;
                input_->clear();
            }
            return true;
        }
        if (keyEvent->key() == Qt::Key_Escape) {
            onClearInput();
            return true;
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::closeEvent(QCloseEvent* event) {
    saveSettings();
    QMainWindow::closeEvent(event);
}

void MainWindow::switchMode(int index) {
    if (index < 0 || index >= static_cast<int>(modeButtons_.size())) {
        return;
    }
    modeButtons_[static_cast<std::size_t>(index)]->setChecked(true);
    modeStack_->setCurrentIndex(index);
    switch (index) {
        case 0:
            input_->setFocus();
            break;
        case 1:
            programmerWidget_->focusInput();
            break;
        case 2:
            break;
        case 3:
            complexWidget_->focusInput();
            break;
        case 4:
            graphWidget_->focusInput();
            break;
        case 5:
            unitConverterWidget_->focusInput();
            break;
        default:
            break;
    }
}

void MainWindow::loadSettings() {
    QSettings settings;
    const QByteArray geometry = settings.value("window/geometry").toByteArray();
    if (!geometry.isEmpty()) {
        restoreGeometry(geometry);
    }
    const bool isRad = settings.value("scientific/angleRad", false).toBool();
    modeButton_->setChecked(isRad);
    const int lastMode = std::clamp(settings.value("window/lastMode", 0).toInt(), 0, 5);
    switchMode(lastMode);
}

void MainWindow::saveSettings() {
    QSettings settings;
    settings.setValue("window/geometry", saveGeometry());
    settings.setValue("window/lastMode", modeStack_->currentIndex());
    settings.setValue("scientific/angleRad", modeButton_->isChecked());
}

void MainWindow::showAboutDialog() {
    QMessageBox::about(
        this,
        "About ProCalc",
        "<h3>ProCalc&nbsp;&nbsp;&nbsp;v1.0.1</h3>"
        "<p>Cross-platform C++20 and Qt6 engineering calculator with six integrated modes.</p>"
        "<p><b>Keyboard Shortcuts:</b><br>"
        "Ctrl+1: Scientific<br>"
        "Ctrl+2: Programmer<br>"
        "Ctrl+3: Matrix<br>"
        "Ctrl+4: Complex<br>"
        "Ctrl+5: Graph<br>"
        "Ctrl+6: Units<br>"
        "F1: About</p>");
}

void MainWindow::onCalculate() {
    const QString text = input_->text().trimmed();
    if (text.isEmpty()) {
        return;
    }
    try {
        const double value = engine_.evaluate(text.toStdString());
        const QString valueText = QString::number(value, 'g', 15);

        exprPreview_->setText(QString("%1 =").arg(text));
        lastResultText_ = valueText;
        hasResult_ = true;
        setResultDisplay(valueText, false);

        if (exprHistory_.isEmpty() || exprHistory_.first() != text) {
            exprHistory_.prepend(text);
        }
        historyIndex_ = -1;

        auto* item = new QListWidgetItem(QString("%1 = %2").arg(text, valueText));
        item->setData(Qt::UserRole, text);
        item->setData(Qt::UserRole + 1, valueText);
        historyList_->insertItem(0, item);

        refreshVariables();
        updateAnsButton();
        input_->selectAll();
    } catch (const std::exception& e) {
        exprPreview_->setText(text);
        hasResult_ = false;
        setResultDisplay(QString::fromUtf8(e.what()), true);
    }
}

void MainWindow::onHistoryItemClicked(QListWidgetItem* item) {
    if (!item) {
        return;
    }
    const QString expr = item->data(Qt::UserRole).toString();
    input_->setText(expr);
    input_->setFocus();
    input_->setCursorPosition(static_cast<int>(expr.size()));
}

void MainWindow::onVariableItemClicked(QListWidgetItem* item) {
    if (!item) {
        return;
    }
    insertText(item->data(Qt::UserRole).toString());
}

void MainWindow::onCopyResult() {
    if (!hasResult_ || lastResultText_.isEmpty()) {
        return;
    }
    QGuiApplication::clipboard()->setText(lastResultText_);
    copyButton_->setText("Copied");
    QTimer::singleShot(1200, this, [this]() {
        copyButton_->setText("Copy");
    });
}

void MainWindow::onClearAll() {
    input_->clear();
    exprPreview_->clear();
    lastResultText_.clear();
    hasResult_ = false;
    historyIndex_ = -1;
    setResultDisplay("0", false);
    input_->setFocus();
}

void MainWindow::onClearInput() {
    input_->clear();
    historyIndex_ = -1;
    input_->setFocus();
}

void MainWindow::onBackspace() {
    input_->backspace();
    input_->setFocus();
}

void MainWindow::onToggleSign() {
    QString text = input_->text().trimmed();
    if (text.isEmpty()) {
        input_->setText("-");
        input_->setFocus();
        return;
    }
    bool ok = false;
    text.toDouble(&ok);
    if (ok) {
        if (text.startsWith('-')) {
            text.remove(0, 1);
        } else {
            text.prepend('-');
        }
        input_->setText(text);
    } else {
        input_->setText(QString("-(%1)").arg(text));
    }
    input_->setFocus();
}

void MainWindow::onClearHistory() {
    historyList_->clear();
    exprHistory_.clear();
    historyIndex_ = -1;
    input_->setFocus();
}

void MainWindow::onClearVariables() {
    engine_.clearVariables();
    refreshVariables();
    updateAnsButton();
    input_->setFocus();
}

void MainWindow::insertText(const QString& text) {
    input_->insert(text);
    input_->setFocus();
}

void MainWindow::wrapOrInsertFunction(const QString& funcName) {
    if (input_->hasSelectedText()) {
        const QString selected = input_->selectedText();
        input_->insert(QString("%1(%2)").arg(funcName, selected));
    } else {
        const int pos = input_->cursorPosition();
        input_->insert(QString("%1()").arg(funcName));
        input_->setCursorPosition(pos + static_cast<int>(funcName.size()) + 1);
    }
    input_->setFocus();
}

void MainWindow::refreshVariables() {
    varsList_->clear();
    const auto& vars = engine_.variables();
    std::vector<std::pair<QString, double>> sorted;
    sorted.reserve(vars.size());
    for (const auto& [name, val] : vars) {
        sorted.emplace_back(QString::fromStdString(name), val);
    }
    std::sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) {
        return a.first < b.first;
    });
    for (const auto& [name, val] : sorted) {
        const QString valueText = QString::number(val, 'g', 15);
        auto* item = new QListWidgetItem(QString("%1 = %2").arg(name, valueText));
        item->setData(Qt::UserRole, name);
        item->setData(Qt::UserRole + 1, valueText);
        varsList_->addItem(item);
    }
}

void MainWindow::setResultDisplay(const QString& text, bool isError) {
    result_->setText(text);
    result_->setProperty("error", isError);
    result_->style()->unpolish(result_);
    result_->style()->polish(result_);
}

void MainWindow::updateAnsButton() {
    ansButton_->setText(QString("ANS: %1").arg(QString::number(engine_.lastResult(), 'g', 8)));
}

QPushButton* MainWindow::makeButton(const QString& label, const QString& role) {
    auto* btn = new QPushButton(label, this);
    btn->setProperty("role", role);
    btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    btn->setCursor(Qt::PointingHandCursor);
    return btn;
}

void MainWindow::applyTheme() {
    setStyleSheet(R"(
        QMainWindow, QWidget, QDialog, QMessageBox {
            background-color: #14171f;
            color: #e2e8f0;
            font-family: "Segoe UI", "Inter", sans-serif;
            font-size: 13px;
        }
        QMessageBox QLabel {
            background: transparent;
            color: #e2e8f0;
        }
        #appTitle {
            color: #f8fafc;
            font-size: 16px;
            font-weight: 700;
            background: transparent;
        }
        #panelTitle, #sectionTitle {
            color: #cbd5e1;
            font-size: 13px;
            font-weight: 600;
            padding: 2px;
            background: transparent;
        }
        #displayCard, #baseCard {
            background-color: #1b202b;
            border: 1px solid #2b3242;
            border-radius: 10px;
        }
        #exprPreview {
            color: #8b95a7;
            font-size: 12px;
            min-height: 18px;
            background: transparent;
        }
        #cursorLabel {
            color: #93c5fd;
            font-family: "Cascadia Mono", "Consolas", monospace;
            font-size: 12px;
            background: transparent;
        }
        #errorHint {
            color: #f87171;
            font-size: 11px;
            background: transparent;
        }
        #resultLabel {
            color: #f8fafc;
            font-size: 24px;
            font-weight: 700;
            min-height: 34px;
            background: transparent;
        }
        #resultLabel[error="true"] {
            color: #f87171;
            font-size: 15px;
            font-weight: 600;
        }
        #baseValue {
            color: #94a3b8;
            font-family: "Cascadia Mono", "Consolas", monospace;
            font-size: 12px;
            background: transparent;
            padding: 2px 4px;
        }
        #baseValue[active="true"] {
            color: #f8fafc;
            font-weight: 700;
        }
        #bitGroupLabel {
            color: #64748b;
            font-family: "Cascadia Mono", "Consolas", monospace;
            font-size: 10px;
            background: transparent;
        }
        #exprInput {
            background-color: #11151d;
            color: #f8fafc;
            border: 1px solid #323a4d;
            border-radius: 8px;
            padding: 6px 10px;
            font-family: "Cascadia Mono", "Consolas", monospace;
            font-size: 13px;
        }
        #exprInput:focus {
            border-color: #3b82f6;
        }
        QComboBox {
            background-color: #11151d;
            color: #f8fafc;
            border: 1px solid #323a4d;
            border-radius: 8px;
            padding: 6px 10px;
            font-size: 12px;
            min-height: 22px;
        }
        QComboBox:hover {
            border-color: #475569;
        }
        QComboBox:focus {
            border-color: #3b82f6;
        }
        QComboBox::drop-down {
            border: none;
            width: 24px;
        }
        QComboBox QAbstractItemView {
            background-color: #1b202b;
            color: #f8fafc;
            border: 1px solid #2b3242;
            selection-background-color: #2a3a57;
            selection-color: #f8fafc;
            outline: 0;
        }
        QCheckBox {
            color: #e2e8f0;
            spacing: 6px;
            background: transparent;
            font-weight: 600;
            font-size: 12px;
        }
        QCheckBox::indicator {
            width: 14px;
            height: 14px;
            border-radius: 3px;
            border: 1px solid #475569;
            background-color: #11151d;
        }
        QCheckBox::indicator:checked {
            background-color: #3b82f6;
            border-color: #3b82f6;
        }
        QSpinBox {
            background-color: #11151d;
            color: #f8fafc;
            border: 1px solid #323a4d;
            border-radius: 6px;
            padding: 3px 6px;
            font-family: "Cascadia Mono", "Consolas", monospace;
            font-size: 12px;
        }
        QSpinBox:focus {
            border-color: #3b82f6;
        }
        QTableWidget {
            background-color: #11151d;
            color: #f8fafc;
            gridline-color: #2b3242;
            border: 1px solid #2b3242;
            border-radius: 6px;
            font-family: "Cascadia Mono", "Consolas", monospace;
            font-size: 12px;
            selection-background-color: #2a3a57;
            selection-color: #f8fafc;
        }
        QTableWidget QLineEdit {
            background-color: #1b202b;
            color: #f8fafc;
            border: 1px solid #3b82f6;
            padding: 0px 2px;
        }
        QHeaderView::section {
            background-color: #181d27;
            color: #94a3b8;
            border: 1px solid #2b3242;
            font-size: 11px;
            font-weight: 600;
            padding: 2px;
        }
        QTableCornerButton::section {
            background-color: #181d27;
            border: 1px solid #2b3242;
        }
        QPushButton {
            border-radius: 8px;
            border: 1px solid transparent;
            padding: 5px 10px;
            font-weight: 600;
        }
        QPushButton:disabled {
            background-color: #181c26;
            color: #475569;
            border-color: #202634;
        }
        QPushButton[role="modeTab"] {
            background-color: #1b202b;
            color: #94a3b8;
            border-color: #2b3242;
            font-size: 12px;
            min-height: 30px;
        }
        QPushButton[role="modeTab"]:hover {
            background-color: #262e3e;
            color: #f1f5f9;
        }
        QPushButton[role="modeTab"]:checked {
            background-color: #3b82f6;
            border-color: #3b82f6;
            color: #ffffff;
        }
        QPushButton[role="subTab"] {
            background-color: #1b202b;
            color: #94a3b8;
            border-color: #2b3242;
            font-size: 11px;
            min-height: 28px;
            padding: 4px 10px;
        }
        QPushButton[role="subTab"]:checked {
            background-color: #26354d;
            border-color: #3b82f6;
            color: #f8fafc;
        }
        QPushButton[role="baseTag"] {
            background-color: #14171f;
            color: #94a3b8;
            border-color: #2a3140;
            font-size: 11px;
            padding: 3px 6px;
        }
        QPushButton[role="baseTag"]:checked {
            background-color: #3b82f6;
            border-color: #3b82f6;
            color: #ffffff;
        }
        QPushButton[role="bit"] {
            background-color: #11151d;
            color: #94a3b8;
            border-color: #2b3242;
            border-radius: 4px;
            padding: 2px;
            font-family: "Cascadia Mono", "Consolas", monospace;
            font-size: 12px;
        }
        QPushButton[role="bit"]:hover {
            border-color: #3b82f6;
        }
        QPushButton[role="bit"]:checked {
            background-color: #2563eb;
            border-color: #3b82f6;
            color: #ffffff;
        }
        QPushButton[role="bit"]:disabled {
            background-color: #14171f;
            color: #334155;
            border-color: #1d222e;
        }
        QPushButton[role="num"] {
            background-color: #252b38;
            color: #f1f5f9;
            font-size: 14px;
        }
        QPushButton[role="num"]:hover {
            background-color: #323a4c;
        }
        QPushButton[role="num"]:pressed {
            background-color: #1d222d;
        }
        QPushButton[role="sci"] {
            background-color: #1d222e;
            color: #cbd5e1;
            border-color: #2a3140;
            font-size: 12px;
        }
        QPushButton[role="sci"]:hover {
            background-color: #293040;
        }
        QPushButton[role="op"] {
            background-color: #26354d;
            color: #93c5fd;
            font-size: 12px;
        }
        QPushButton[role="op"]:hover {
            background-color: #314563;
        }
        QPushButton[role="clear"] {
            background-color: #382329;
            color: #fca5a5;
            font-size: 12px;
        }
        QPushButton[role="clear"]:hover {
            background-color: #4a2e36;
        }
        QPushButton[role="equals"] {
            background-color: #3b82f6;
            color: #ffffff;
            font-size: 14px;
        }
        QPushButton[role="equals"]:hover {
            background-color: #2563eb;
        }
        QPushButton[role="equals"]:pressed {
            background-color: #1d4ed8;
        }
        QPushButton[role="util"] {
            background-color: #1b202b;
            color: #cbd5e1;
            border-color: #2b3242;
            font-size: 12px;
            min-height: 28px;
        }
        QPushButton[role="util"]:hover {
            background-color: #272e3d;
        }
        QPushButton[role="util"]:checked {
            background-color: #3b82f6;
            border-color: #3b82f6;
            color: #ffffff;
        }
        QTabWidget::pane {
            background-color: #1b202b;
            border: 1px solid #2b3242;
            border-radius: 8px;
        }
        QTabBar::tab {
            background-color: #14171f;
            color: #94a3b8;
            padding: 7px 14px;
            border: 1px solid #2b3242;
            border-bottom: none;
            border-top-left-radius: 6px;
            border-top-right-radius: 6px;
            margin-right: 2px;
        }
        QTabBar::tab:selected {
            background-color: #1b202b;
            color: #f8fafc;
        }
        QListWidget {
            background-color: #11151d;
            border: 1px solid #2b3242;
            border-radius: 6px;
            padding: 4px;
            font-family: "Cascadia Mono", "Consolas", monospace;
            font-size: 12px;
        }
        QListWidget::item {
            padding: 7px 8px;
            border-radius: 4px;
        }
        QListWidget::item:hover {
            background-color: #222938;
        }
        QListWidget::item:selected {
            background-color: #2a3a57;
            color: #f8fafc;
        }
        QSplitter::handle {
            background-color: #232936;
            width: 2px;
        }
    )");
}
#include "ComplexWidget.hpp"
#include <QButtonGroup>
#include <QClipboard>
#include <QEvent>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSizePolicy>
#include <QSplitter>
#include <QStyle>
#include <QTabWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>
#include <exception>
#include <utility>
#include <vector>

ComplexWidget::ComplexWidget(QWidget* parent) : QWidget(parent) {
    auto* rootLayout = new QHBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);

    auto* splitter = new QSplitter(Qt::Horizontal, this);
    rootLayout->addWidget(splitter);

    auto* calcPanel = new QWidget(splitter);
    calcPanel->setMinimumWidth(460);
    auto* calcLayout = new QVBoxLayout(calcPanel);
    calcLayout->setContentsMargins(0, 0, 10, 0);
    calcLayout->setSpacing(8);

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
    displayLayout->setContentsMargins(14, 10, 14, 10);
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
    input_->setPlaceholderText("Example: (3 + 4i) * 2@30   or   sqrt(-9)   or   z = 5@-45");
    input_->installEventFilter(this);

    displayLayout->addWidget(exprPreview_);
    displayLayout->addWidget(result_);
    displayLayout->addWidget(input_);

    auto* repCard = new QWidget(calcPanel);
    repCard->setObjectName("baseCard");
    auto* repLayout = new QGridLayout(repCard);
    repLayout->setContentsMargins(8, 6, 8, 6);
    repLayout->setHorizontalSpacing(10);
    repLayout->setVerticalSpacing(4);

    auto* fmtGroup = new QButtonGroup(this);
    fmtGroup->setExclusive(true);

    struct FormatRowSpec {
        const char* label;
        procalc::ComplexFormat fmt;
        QLabel** target;
    };

    const FormatRowSpec fmtRows[3] = {
        {"RECT", procalc::ComplexFormat::Rect, &rectValue_},
        {"POLAR", procalc::ComplexFormat::Polar, &polarValue_},
        {"EXP", procalc::ComplexFormat::Exp, &expValue_}
    };

    for (int i = 0; i < 3; ++i) {
        auto* tagBtn = makeButton(fmtRows[i].label, "baseTag");
        tagBtn->setCheckable(true);
        tagBtn->setFixedWidth(60);
        tagBtn->setChecked(fmtRows[i].fmt == procalc::ComplexFormat::Rect);
        fmtGroup->addButton(tagBtn);

        auto* valLabel = new QLabel("0", repCard);
        valLabel->setObjectName("baseValue");
        valLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        valLabel->setWordWrap(true);
        *fmtRows[i].target = valLabel;

        repLayout->addWidget(tagBtn, i, 0);
        repLayout->addWidget(valLabel, i, 1, 1, 3);

        const procalc::ComplexFormat targetFmt = fmtRows[i].fmt;
        connect(tagBtn, &QPushButton::clicked, this, [this, targetFmt]() {
            setActiveFormat(targetFmt);
        });
    }

    auto* reTag = new QLabel("RE", repCard);
    reTag->setObjectName("sectionTitle");
    reValue_ = new QLabel("0", repCard);
    reValue_->setObjectName("baseValue");
    reValue_->setTextInteractionFlags(Qt::TextSelectableByMouse);

    auto* imTag = new QLabel("IM", repCard);
    imTag->setObjectName("sectionTitle");
    imValue_ = new QLabel("0", repCard);
    imValue_->setObjectName("baseValue");
    imValue_->setTextInteractionFlags(Qt::TextSelectableByMouse);

    repLayout->addWidget(reTag, 3, 0);
    repLayout->addWidget(reValue_, 3, 1);
    repLayout->addWidget(imTag, 3, 2);
    repLayout->addWidget(imValue_, 3, 3);
    repLayout->setColumnStretch(1, 1);
    repLayout->setColumnStretch(3, 1);

    auto* grid = new QGridLayout();
    grid->setSpacing(5);

    struct KeySpec {
        const char* label;
        const char* role;
        const char* value;
        bool isFunc;
    };

    const KeySpec keys[8][6] = {
        {{"real", "sci", "real", true}, {"imag", "sci", "imag", true}, {"abs", "sci", "abs", true}, {"arg", "sci", "arg", true}, {"conj", "sci", "conj", true}, {"polar", "sci", "polar", true}},
        {{"sin", "sci", "sin", true}, {"cos", "sci", "cos", true}, {"tan", "sci", "tan", true}, {"asin", "sci", "asin", true}, {"acos", "sci", "acos", true}, {"atan", "sci", "atan", true}},
        {{"sqrt", "sci", "sqrt", true}, {"exp", "sci", "exp", true}, {"ln", "sci", "ln", true}, {"log", "sci", "log", true}, {"pow", "sci", "pow", true}, {"rect", "sci", "rect", true}},
        {{"pi", "sci", "pi", false}, {"e", "sci", "e", false}, {"i", "op", "i", false}, {"(", "sci", "(", false}, {")", "sci", ")", false}, {"< (@)", "op", "@", false}},
        {{"x^y", "op", "^", false}, {"7", "num", "7", false}, {"8", "num", "8", false}, {"9", "num", "9", false}, {"CE", "clear", "", false}, {"C", "clear", "", false}},
        {{"z=", "op", "z = ", false}, {"4", "num", "4", false}, {"5", "num", "5", false}, {"6", "num", "6", false}, {"<-", "clear", "", false}, {"/", "op", " / ", false}},
        {{",", "sci", ", ", false}, {"1", "num", "1", false}, {"2", "num", "2", false}, {"3", "num", "3", false}, {"*", "op", " * ", false}, {"-", "op", " - ", false}},
        {{"+/-", "num", "", false}, {"0", "num", "0", false}, {".", "num", ".", false}, {"j", "op", "j", false}, {"+", "op", " + ", false}, {"=", "equals", "", false}}
    };

    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 6; ++c) {
            const KeySpec& spec = keys[r][c];
            auto* btn = makeButton(spec.label, spec.role);
            btn->setMinimumHeight(r < 3 ? 33 : 36);
            grid->addWidget(btn, r, c);

            const QString label = QString::fromLatin1(spec.label);
            if (label == "=") {
                connect(btn, &QPushButton::clicked, this, &ComplexWidget::onCalculate);
            } else if (label == "C") {
                connect(btn, &QPushButton::clicked, this, &ComplexWidget::onClearAll);
            } else if (label == "CE") {
                connect(btn, &QPushButton::clicked, this, &ComplexWidget::onClearInput);
            } else if (label == "<-") {
                connect(btn, &QPushButton::clicked, this, &ComplexWidget::onBackspace);
            } else if (label == "+/-") {
                connect(btn, &QPushButton::clicked, this, &ComplexWidget::onToggleSign);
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
    calcLayout->addWidget(repCard);
    calcLayout->addLayout(grid, 1);

    auto* sidePanel = new QWidget(splitter);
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

    splitter->addWidget(calcPanel);
    splitter->addWidget(sidePanel);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);
    splitter->setSizes({600, 260});

    connect(input_, &QLineEdit::returnPressed, this, &ComplexWidget::onCalculate);
    connect(modeButton_, &QPushButton::toggled, this, [this](bool isRad) {
        engine_.setAngleMode(isRad ? procalc::AngleMode::Rad : procalc::AngleMode::Deg);
        modeButton_->setText(isRad ? "RAD" : "DEG");
        refreshDisplays();
        refreshVariables();
    });
    connect(ansButton_, &QPushButton::clicked, this, [this]() {
        insertText("ans");
    });
    connect(copyButton_, &QPushButton::clicked, this, &ComplexWidget::onCopyResult);
    connect(historyList_, &QListWidget::itemClicked, this, &ComplexWidget::onHistoryItemClicked);
    connect(varsList_, &QListWidget::itemClicked, this, &ComplexWidget::onVariableItemClicked);
    connect(clearHistoryBtn, &QPushButton::clicked, this, &ComplexWidget::onClearHistory);
    connect(clearVarsBtn, &QPushButton::clicked, this, &ComplexWidget::onClearVariables);

    refreshDisplays();
    updateAnsButton();
}

void ComplexWidget::focusInput() {
    input_->setFocus();
}

bool ComplexWidget::eventFilter(QObject* watched, QEvent* event) {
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
    return QWidget::eventFilter(watched, event);
}

void ComplexWidget::onCalculate() {
    const QString text = input_->text().trimmed();
    if (text.isEmpty()) {
        return;
    }
    try {
        const procalc::Complex val = engine_.evaluate(text.toStdString());
        const QString displayText = QString::fromStdString(
            procalc::ComplexEngine::format(val, activeFormat_, engine_.angleMode()));

        exprPreview_->setText(QString("%1 =").arg(text));
        hasResult_ = true;
        lastResultText_ = displayText;
        setResultDisplay(displayText, false);

        if (exprHistory_.isEmpty() || exprHistory_.first() != text) {
            exprHistory_.prepend(text);
        }
        historyIndex_ = -1;

        auto* item = new QListWidgetItem(QString("%1 = %2").arg(text, displayText));
        item->setData(Qt::UserRole, text);
        historyList_->insertItem(0, item);

        refreshDisplays();
        refreshVariables();
        updateAnsButton();
        input_->selectAll();
    } catch (const std::exception& e) {
        exprPreview_->setText(text);
        hasResult_ = false;
        setResultDisplay(QString::fromUtf8(e.what()), true);
    }
}

void ComplexWidget::onHistoryItemClicked(QListWidgetItem* item) {
    if (!item) {
        return;
    }
    const QString expr = item->data(Qt::UserRole).toString();
    input_->setText(expr);
    input_->setFocus();
    input_->setCursorPosition(static_cast<int>(expr.size()));
}

void ComplexWidget::onVariableItemClicked(QListWidgetItem* item) {
    if (!item) {
        return;
    }
    insertText(item->data(Qt::UserRole).toString());
}

void ComplexWidget::onCopyResult() {
    if (!hasResult_ || lastResultText_.isEmpty()) {
        return;
    }
    QGuiApplication::clipboard()->setText(lastResultText_);
    copyButton_->setText("Copied");
    QTimer::singleShot(1200, this, [this]() {
        copyButton_->setText("Copy");
    });
}

void ComplexWidget::onClearAll() {
    input_->clear();
    exprPreview_->clear();
    lastResultText_.clear();
    hasResult_ = false;
    historyIndex_ = -1;
    setResultDisplay("0", false);
    input_->setFocus();
}

void ComplexWidget::onClearInput() {
    input_->clear();
    historyIndex_ = -1;
    input_->setFocus();
}

void ComplexWidget::onBackspace() {
    input_->backspace();
    input_->setFocus();
}

void ComplexWidget::onToggleSign() {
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

void ComplexWidget::onClearHistory() {
    historyList_->clear();
    exprHistory_.clear();
    historyIndex_ = -1;
    input_->setFocus();
}

void ComplexWidget::onClearVariables() {
    engine_.clearVariables();
    refreshDisplays();
    refreshVariables();
    updateAnsButton();
    input_->setFocus();
}

void ComplexWidget::setActiveFormat(procalc::ComplexFormat fmt) {
    activeFormat_ = fmt;
    refreshDisplays();
    input_->setFocus();
}

void ComplexWidget::insertText(const QString& text) {
    input_->insert(text);
    input_->setFocus();
}

void ComplexWidget::wrapOrInsertFunction(const QString& funcName) {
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

void ComplexWidget::refreshDisplays() {
    const procalc::Complex z = engine_.lastResult();
    const procalc::AngleMode mode = engine_.angleMode();

    rectValue_->setText(QString::fromStdString(procalc::ComplexEngine::formatRect(z)));
    polarValue_->setText(QString::fromStdString(procalc::ComplexEngine::formatPolar(z, mode)));
    expValue_->setText(QString::fromStdString(procalc::ComplexEngine::formatExp(z)));
    reValue_->setText(QString::fromStdString(procalc::ComplexEngine::formatReal(z.real())));
    imValue_->setText(QString::fromStdString(procalc::ComplexEngine::formatReal(z.imag())));

    auto mark = [](QLabel* lbl, bool active) {
        lbl->setProperty("active", active);
        lbl->style()->unpolish(lbl);
        lbl->style()->polish(lbl);
    };

    mark(rectValue_, activeFormat_ == procalc::ComplexFormat::Rect);
    mark(polarValue_, activeFormat_ == procalc::ComplexFormat::Polar);
    mark(expValue_, activeFormat_ == procalc::ComplexFormat::Exp);

    if (hasResult_) {
        const QString formatted = QString::fromStdString(
            procalc::ComplexEngine::format(z, activeFormat_, mode));
        lastResultText_ = formatted;
        setResultDisplay(formatted, false);
    }
}

void ComplexWidget::refreshVariables() {
    varsList_->clear();
    const auto& vars = engine_.variables();
    std::vector<std::pair<QString, procalc::Complex>> sorted;
    sorted.reserve(vars.size());
    for (const auto& [name, val] : vars) {
        sorted.emplace_back(QString::fromStdString(name), val);
    }
    std::sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) {
        return a.first < b.first;
    });
    for (const auto& [name, val] : sorted) {
        const QString valueText = QString::fromStdString(
            procalc::ComplexEngine::format(val, activeFormat_, engine_.angleMode()));
        auto* item = new QListWidgetItem(QString("%1 = %2").arg(name, valueText));
        item->setData(Qt::UserRole, name);
        varsList_->addItem(item);
    }
}

void ComplexWidget::updateAnsButton() {
    const QString shortAns = QString::fromStdString(
        procalc::ComplexEngine::formatRect(engine_.lastResult(), 6));
    ansButton_->setText(QString("ANS: %1").arg(shortAns));
}

void ComplexWidget::setResultDisplay(const QString& text, bool isError) {
    result_->setText(text);
    result_->setProperty("error", isError);
    result_->style()->unpolish(result_);
    result_->style()->polish(result_);
}

QPushButton* ComplexWidget::makeButton(const QString& label, const QString& role) {
    auto* btn = new QPushButton(label, this);
    btn->setProperty("role", role);
    btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    btn->setCursor(Qt::PointingHandCursor);
    return btn;
}
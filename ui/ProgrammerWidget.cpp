#include "ProgrammerWidget.hpp"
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
#include <QStackedWidget>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>
#include <cstddef>
#include <exception>

ProgrammerWidget::ProgrammerWidget(QWidget* parent) : QWidget(parent) {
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

    wordSizeButton_ = makeButton("QWORD (64-bit)", "util");
    wordSizeButton_->setMinimumWidth(120);

    signedButton_ = makeButton("SIGNED", "util");
    signedButton_->setCheckable(true);
    signedButton_->setChecked(true);
    signedButton_->setFixedWidth(92);

    copyButton_ = makeButton("Copy", "util");
    copyButton_->setFixedWidth(74);

    auto* subViewGroup = new QButtonGroup(this);
    subViewGroup->setExclusive(true);
    auto* keypadTabBtn = makeButton("Keypad", "subTab");
    keypadTabBtn->setCheckable(true);
    keypadTabBtn->setChecked(true);
    auto* bitTabBtn = makeButton("Bit Toggle", "subTab");
    bitTabBtn->setCheckable(true);
    subViewGroup->addButton(keypadTabBtn);
    subViewGroup->addButton(bitTabBtn);

    statusRow->addWidget(wordSizeButton_);
    statusRow->addWidget(signedButton_);
    statusRow->addStretch(1);
    statusRow->addWidget(keypadTabBtn);
    statusRow->addWidget(bitTabBtn);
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
    input_->setPlaceholderText("Example: (0xFF AND 0x0F) << 2   or   0b1010 XOR 0b1100");
    input_->installEventFilter(this);

    displayLayout->addWidget(exprPreview_);
    displayLayout->addWidget(result_);
    displayLayout->addWidget(input_);

    auto* baseCard = new QWidget(calcPanel);
    baseCard->setObjectName("baseCard");
    auto* baseLayout = new QGridLayout(baseCard);
    baseLayout->setContentsMargins(8, 6, 8, 6);
    baseLayout->setHorizontalSpacing(10);
    baseLayout->setVerticalSpacing(4);

    auto* baseGroup = new QButtonGroup(this);
    baseGroup->setExclusive(true);

    struct BaseRowSpec {
        const char* label;
        procalc::NumberBase base;
        QLabel** target;
    };

    const BaseRowSpec baseRows[4] = {
        {"HEX", procalc::NumberBase::Hex, &hexValue_},
        {"DEC", procalc::NumberBase::Dec, &decValue_},
        {"OCT", procalc::NumberBase::Oct, &octValue_},
        {"BIN", procalc::NumberBase::Bin, &binValue_}
    };

    for (int i = 0; i < 4; ++i) {
        auto* tagBtn = makeButton(baseRows[i].label, "baseTag");
        tagBtn->setCheckable(true);
        tagBtn->setFixedWidth(56);
        tagBtn->setChecked(baseRows[i].base == procalc::NumberBase::Dec);
        baseGroup->addButton(tagBtn);

        auto* valLabel = new QLabel("0", baseCard);
        valLabel->setObjectName("baseValue");
        valLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        valLabel->setWordWrap(true);
        *baseRows[i].target = valLabel;

        baseLayout->addWidget(tagBtn, i, 0);
        baseLayout->addWidget(valLabel, i, 1);

        const procalc::NumberBase targetBase = baseRows[i].base;
        connect(tagBtn, &QPushButton::clicked, this, [this, targetBase]() {
            setActiveBase(targetBase);
        });
    }
    baseLayout->setColumnStretch(1, 1);

    inputStack_ = new QStackedWidget(calcPanel);

    auto* keypadPage = new QWidget(inputStack_);
    auto* grid = new QGridLayout(keypadPage);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setSpacing(5);

    struct KeySpec {
        const char* label;
        const char* role;
        const char* value;
        int minRadix;
    };

    const KeySpec keys[7][6] = {
        {{"AND", "op", " AND ", 0}, {"OR", "op", " OR ", 0}, {"XOR", "op", " XOR ", 0}, {"NOT", "op", "NOT ", 0}, {"NAND", "op", " NAND ", 0}, {"NOR", "op", " NOR ", 0}},
        {{"<<", "op", " << ", 0}, {">>", "op", " >> ", 0}, {"ROL", "op", " ROL ", 0}, {"ROR", "op", " ROR ", 0}, {"(", "sci", "(", 0}, {")", "sci", ")", 0}},
        {{"A", "num", "A", 16}, {"B", "num", "B", 16}, {"CE", "clear", "", 0}, {"AC", "clear", "", 0}, {"<-", "clear", "", 0}, {"/", "op", " / ", 0}},
        {{"C", "num", "C", 16}, {"D", "num", "D", 16}, {"7", "num", "7", 8}, {"8", "num", "8", 10}, {"9", "num", "9", 10}, {"*", "op", " * ", 0}},
        {{"E", "num", "E", 16}, {"F", "num", "F", 16}, {"4", "num", "4", 8}, {"5", "num", "5", 8}, {"6", "num", "6", 8}, {"-", "op", " - ", 0}},
        {{"0x", "sci", "0x", 0}, {"0b", "sci", "0b", 0}, {"1", "num", "1", 2}, {"2", "num", "2", 8}, {"3", "num", "3", 8}, {"+", "op", " + ", 0}},
        {{"MOD", "op", " MOD ", 0}, {"ANS", "sci", "ANS", 0}, {"+/-", "num", "", 0}, {"0", "num", "0", 2}, {"0o", "sci", "0o", 0}, {"=", "equals", "", 0}}
    };

    for (int r = 0; r < 7; ++r) {
        for (int c = 0; c < 6; ++c) {
            const KeySpec& spec = keys[r][c];
            auto* btn = makeButton(spec.label, spec.role);
            btn->setMinimumHeight(34);
            grid->addWidget(btn, r, c);

            if (spec.minRadix > 0) {
                digitButtons_.emplace_back(btn, spec.minRadix);
            }

            const QString label = QString::fromLatin1(spec.label);
            if (label == "=") {
                connect(btn, &QPushButton::clicked, this, &ProgrammerWidget::onCalculate);
            } else if (label == "AC") {
                connect(btn, &QPushButton::clicked, this, &ProgrammerWidget::onClearAll);
            } else if (label == "CE") {
                connect(btn, &QPushButton::clicked, this, &ProgrammerWidget::onClearInput);
            } else if (label == "<-") {
                connect(btn, &QPushButton::clicked, this, &ProgrammerWidget::onBackspace);
            } else if (label == "+/-") {
                connect(btn, &QPushButton::clicked, this, &ProgrammerWidget::onToggleSign);
            } else {
                const QString val = QString::fromLatin1(spec.value);
                connect(btn, &QPushButton::clicked, this, [this, val]() {
                    insertText(val);
                });
            }
        }
    }

    auto* bitPage = new QWidget(inputStack_);
    auto* bitOuterLayout = new QVBoxLayout(bitPage);
    bitOuterLayout->setContentsMargins(6, 10, 6, 10);
    auto* bitCard = new QWidget(bitPage);
    bitCard->setObjectName("baseCard");
    auto* bitGrid = new QGridLayout(bitCard);
    bitGrid->setContentsMargins(10, 12, 10, 12);
    bitGrid->setHorizontalSpacing(10);
    bitGrid->setVerticalSpacing(14);

    bitButtons_.assign(64, nullptr);

    for (int row = 0; row < 4; ++row) {
        const int rowHigh = 63 - row * 16;
        for (int group = 0; group < 4; ++group) {
            const int groupHigh = rowHigh - group * 4;
            const int groupLow = groupHigh - 3;

            auto* groupBox = new QWidget(bitCard);
            auto* groupLayout = new QVBoxLayout(groupBox);
            groupLayout->setContentsMargins(0, 0, 0, 0);
            groupLayout->setSpacing(3);

            auto* btnRow = new QHBoxLayout();
            btnRow->setSpacing(2);
            for (int b = groupHigh; b >= groupLow; --b) {
                auto* bitBtn = new QPushButton("0", groupBox);
                bitBtn->setProperty("role", "bit");
                bitBtn->setCheckable(true);
                bitBtn->setMinimumSize(22, 26);
                bitBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
                bitBtn->setCursor(Qt::PointingHandCursor);
                btnRow->addWidget(bitBtn);
                bitButtons_[static_cast<std::size_t>(b)] = bitBtn;

                const auto bitIndex = static_cast<unsigned>(b);
                connect(bitBtn, &QPushButton::clicked, this, [this, bitIndex]() {
                    engine_.toggleBit(bitIndex);
                    const std::uint64_t val = engine_.lastResult();
                    exprPreview_->setText(QString("Bit %1 toggled").arg(bitIndex));
                    lastResultText_ = QString::fromStdString(engine_.format(val, engine_.base()));
                    hasResult_ = true;
                    setResultDisplay(QString::fromStdString(engine_.formatGrouped(val, engine_.base())), false);
                    refreshBaseDisplays();
                    refreshBitButtons();
                });
            }

            auto* idxRow = new QHBoxLayout();
            idxRow->setContentsMargins(2, 0, 2, 0);
            auto* highLbl = new QLabel(QString::number(groupHigh), groupBox);
            highLbl->setObjectName("bitGroupLabel");
            auto* lowLbl = new QLabel(QString::number(groupLow), groupBox);
            lowLbl->setObjectName("bitGroupLabel");
            idxRow->addWidget(highLbl);
            idxRow->addStretch(1);
            idxRow->addWidget(lowLbl);

            groupLayout->addLayout(btnRow);
            groupLayout->addLayout(idxRow);
            bitGrid->addWidget(groupBox, row, group);
        }
    }

    bitOuterLayout->addWidget(bitCard);
    bitOuterLayout->addStretch(1);

    inputStack_->addWidget(keypadPage);
    inputStack_->addWidget(bitPage);

    calcLayout->addLayout(statusRow);
    calcLayout->addWidget(displayCard);
    calcLayout->addWidget(baseCard);
    calcLayout->addWidget(inputStack_, 1);

    auto* sidePanel = new QWidget(splitter);
    sidePanel->setMinimumWidth(220);
    auto* sideLayout = new QVBoxLayout(sidePanel);
    sideLayout->setContentsMargins(6, 0, 0, 0);
    sideLayout->setSpacing(8);

    auto* historyTitle = new QLabel("Programmer History", sidePanel);
    historyTitle->setObjectName("panelTitle");
    historyList_ = new QListWidget(sidePanel);
    auto* clearHistoryBtn = makeButton("Clear History", "util");

    sideLayout->addWidget(historyTitle);
    sideLayout->addWidget(historyList_, 1);
    sideLayout->addWidget(clearHistoryBtn);

    splitter->addWidget(calcPanel);
    splitter->addWidget(sidePanel);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);
    splitter->setSizes({540, 260});

    connect(input_, &QLineEdit::returnPressed, this, &ProgrammerWidget::onCalculate);
    connect(wordSizeButton_, &QPushButton::clicked, this, &ProgrammerWidget::onCycleWordSize);
    connect(signedButton_, &QPushButton::toggled, this, &ProgrammerWidget::onToggleSigned);
    connect(copyButton_, &QPushButton::clicked, this, &ProgrammerWidget::onCopyResult);
    connect(historyList_, &QListWidget::itemClicked, this, &ProgrammerWidget::onHistoryItemClicked);
    connect(clearHistoryBtn, &QPushButton::clicked, this, &ProgrammerWidget::onClearHistory);
    connect(keypadTabBtn, &QPushButton::clicked, this, [this]() {
        inputStack_->setCurrentIndex(0);
        input_->setFocus();
    });
    connect(bitTabBtn, &QPushButton::clicked, this, [this]() {
        inputStack_->setCurrentIndex(1);
    });

    refreshDigitButtons();
    refreshBaseDisplays();
    refreshBitButtons();
}

void ProgrammerWidget::focusInput() {
    input_->setFocus();
}

bool ProgrammerWidget::eventFilter(QObject* watched, QEvent* event) {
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

void ProgrammerWidget::onCalculate() {
    const QString text = input_->text().trimmed();
    if (text.isEmpty()) {
        return;
    }
    try {
        const std::uint64_t val = engine_.evaluate(text.toStdString());
        const QString rawResult = QString::fromStdString(engine_.format(val, engine_.base()));
        const QString displayResult = QString::fromStdString(engine_.formatGrouped(val, engine_.base()));

        exprPreview_->setText(QString("%1 =").arg(text));
        lastResultText_ = rawResult;
        hasResult_ = true;
        setResultDisplay(displayResult, false);

        if (exprHistory_.isEmpty() || exprHistory_.first() != text) {
            exprHistory_.prepend(text);
        }
        historyIndex_ = -1;

        auto* item = new QListWidgetItem(QString("%1 = %2").arg(text, rawResult));
        item->setData(Qt::UserRole, text);
        historyList_->insertItem(0, item);

        refreshBaseDisplays();
        refreshBitButtons();
        input_->selectAll();
    } catch (const std::exception& e) {
        exprPreview_->setText(text);
        hasResult_ = false;
        setResultDisplay(QString::fromUtf8(e.what()), true);
    }
}

void ProgrammerWidget::onCycleWordSize() {
    switch (engine_.wordSize()) {
        case procalc::WordSize::Bit64:
            engine_.setWordSize(procalc::WordSize::Bit32);
            wordSizeButton_->setText("DWORD (32-bit)");
            break;
        case procalc::WordSize::Bit32:
            engine_.setWordSize(procalc::WordSize::Bit16);
            wordSizeButton_->setText("WORD (16-bit)");
            break;
        case procalc::WordSize::Bit16:
            engine_.setWordSize(procalc::WordSize::Bit8);
            wordSizeButton_->setText("BYTE (8-bit)");
            break;
        case procalc::WordSize::Bit8:
            engine_.setWordSize(procalc::WordSize::Bit64);
            wordSizeButton_->setText("QWORD (64-bit)");
            break;
    }
    const std::uint64_t val = engine_.lastResult();
    lastResultText_ = QString::fromStdString(engine_.format(val, engine_.base()));
    setResultDisplay(QString::fromStdString(engine_.formatGrouped(val, engine_.base())), false);
    refreshBaseDisplays();
    refreshBitButtons();
    input_->setFocus();
}

void ProgrammerWidget::onToggleSigned(bool isSigned) {
    engine_.setSigned(isSigned);
    signedButton_->setText(isSigned ? "SIGNED" : "UNSIGNED");
    const std::uint64_t val = engine_.lastResult();
    if (engine_.base() == procalc::NumberBase::Dec) {
        lastResultText_ = QString::fromStdString(engine_.format(val, engine_.base()));
        setResultDisplay(QString::fromStdString(engine_.formatGrouped(val, engine_.base())), false);
    }
    refreshBaseDisplays();
    input_->setFocus();
}

void ProgrammerWidget::onCopyResult() {
    if (!hasResult_ || lastResultText_.isEmpty()) {
        return;
    }
    QGuiApplication::clipboard()->setText(lastResultText_);
    copyButton_->setText("Copied");
    QTimer::singleShot(1200, this, [this]() {
        copyButton_->setText("Copy");
    });
}

void ProgrammerWidget::onClearAll() {
    input_->clear();
    exprPreview_->clear();
    engine_.setLastResult(0);
    lastResultText_ = "0";
    hasResult_ = false;
    historyIndex_ = -1;
    setResultDisplay("0", false);
    refreshBaseDisplays();
    refreshBitButtons();
    input_->setFocus();
}

void ProgrammerWidget::onClearInput() {
    input_->clear();
    historyIndex_ = -1;
    input_->setFocus();
}

void ProgrammerWidget::onBackspace() {
    input_->backspace();
    input_->setFocus();
}

void ProgrammerWidget::onToggleSign() {
    QString text = input_->text().trimmed();
    if (text.isEmpty()) {
        const std::uint64_t negated = ((~engine_.lastResult()) + 1ULL) & engine_.mask();
        engine_.setLastResult(negated);
        lastResultText_ = QString::fromStdString(engine_.format(negated, engine_.base()));
        hasResult_ = true;
        setResultDisplay(QString::fromStdString(engine_.formatGrouped(negated, engine_.base())), false);
        refreshBaseDisplays();
        refreshBitButtons();
        input_->setFocus();
        return;
    }
    if (text.startsWith('-')) {
        text.remove(0, 1);
    } else {
        text.prepend('-');
    }
    input_->setText(text);
    input_->setFocus();
}

void ProgrammerWidget::onHistoryItemClicked(QListWidgetItem* item) {
    if (!item) {
        return;
    }
    const QString expr = item->data(Qt::UserRole).toString();
    input_->setText(expr);
    input_->setFocus();
    input_->setCursorPosition(static_cast<int>(expr.size()));
}

void ProgrammerWidget::onClearHistory() {
    historyList_->clear();
    exprHistory_.clear();
    historyIndex_ = -1;
    input_->setFocus();
}

void ProgrammerWidget::setActiveBase(procalc::NumberBase base) {
    engine_.setBase(base);
    const std::uint64_t val = engine_.lastResult();
    lastResultText_ = QString::fromStdString(engine_.format(val, base));
    setResultDisplay(QString::fromStdString(engine_.formatGrouped(val, base)), false);
    refreshDigitButtons();
    refreshBaseDisplays();
    input_->setFocus();
}

void ProgrammerWidget::insertText(const QString& text) {
    input_->insert(text);
    input_->setFocus();
}

void ProgrammerWidget::refreshBaseDisplays() {
    const std::uint64_t val = engine_.lastResult();
    const procalc::NumberBase active = engine_.base();

    hexValue_->setText(QString::fromStdString(engine_.formatGrouped(val, procalc::NumberBase::Hex)));
    decValue_->setText(QString::fromStdString(engine_.formatGrouped(val, procalc::NumberBase::Dec)));
    octValue_->setText(QString::fromStdString(engine_.formatGrouped(val, procalc::NumberBase::Oct)));
    binValue_->setText(QString::fromStdString(engine_.formatGrouped(val, procalc::NumberBase::Bin)));

    auto mark = [](QLabel* lbl, bool isActive) {
        lbl->setProperty("active", isActive);
        lbl->style()->unpolish(lbl);
        lbl->style()->polish(lbl);
    };

    mark(hexValue_, active == procalc::NumberBase::Hex);
    mark(decValue_, active == procalc::NumberBase::Dec);
    mark(octValue_, active == procalc::NumberBase::Oct);
    mark(binValue_, active == procalc::NumberBase::Bin);
}

void ProgrammerWidget::refreshBitButtons() {
    const std::uint64_t val = engine_.lastResult();
    const auto activeBits = static_cast<unsigned>(engine_.wordSize());
    for (unsigned b = 0; b < 64; ++b) {
        QPushButton* btn = bitButtons_[b];
        if (!btn) {
            continue;
        }
        const bool enabled = b < activeBits;
        const bool isSet = enabled && ((val >> b) & 1ULL) != 0ULL;
        btn->setEnabled(enabled);
        btn->setChecked(isSet);
        btn->setText(isSet ? "1" : "0");
    }
}

void ProgrammerWidget::refreshDigitButtons() {
    const int currentRadix = static_cast<int>(engine_.base());
    for (const auto& [btn, minRadix] : digitButtons_) {
        btn->setEnabled(currentRadix >= minRadix);
    }
}

void ProgrammerWidget::setResultDisplay(const QString& text, bool isError) {
    result_->setText(text);
    result_->setProperty("error", isError);
    result_->style()->unpolish(result_);
    result_->style()->polish(result_);
}

QPushButton* ProgrammerWidget::makeButton(const QString& label, const QString& role) {
    auto* btn = new QPushButton(label, this);
    btn->setProperty("role", role);
    btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    btn->setCursor(Qt::PointingHandCursor);
    return btn;
}
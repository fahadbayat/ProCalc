#include "UnitConverterWidget.hpp"
#include "core/Engine.hpp"
#include "core/UnitConverter.hpp"
#include <QAbstractItemView>
#include <QClipboard>
#include <QComboBox>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QSpinBox>
#include <QSplitter>
#include <QStyle>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTimer>
#include <QVBoxLayout>
#include <cmath>
#include <cstddef>
#include <exception>

UnitConverterWidget::UnitConverterWidget(QWidget* parent) : QWidget(parent) {
    auto* rootLayout = new QHBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);

    auto* splitter = new QSplitter(Qt::Horizontal, this);
    rootLayout->addWidget(splitter);

    auto* mainPanel = new QWidget(splitter);
    mainPanel->setMinimumWidth(500);
    auto* mainLayout = new QVBoxLayout(mainPanel);
    mainLayout->setContentsMargins(0, 0, 10, 0);
    mainLayout->setSpacing(10);

    auto* topBar = new QHBoxLayout();
    topBar->setSpacing(8);

    auto* catLbl = new QLabel("Category:", mainPanel);
    catLbl->setObjectName("sectionTitle");

    categoryCombo_ = new QComboBox(mainPanel);
    const auto& cats = procalc::UnitConverter::categories();
    for (const auto& cat : cats) {
        categoryCombo_->addItem(QString::fromStdString(cat.name));
    }
    categoryCombo_->setMinimumWidth(180);

    auto* precLbl = new QLabel("Precision:", mainPanel);
    precLbl->setObjectName("sectionTitle");
    precisionSpin_ = new QSpinBox(mainPanel);
    precisionSpin_->setRange(2, 15);
    precisionSpin_->setValue(10);
    precisionSpin_->setFixedWidth(60);

    copyButton_ = makeButton("Copy", "util");
    copyButton_->setFixedWidth(78);

    topBar->addWidget(catLbl);
    topBar->addWidget(categoryCombo_, 1);
    topBar->addSpacing(8);
    topBar->addWidget(precLbl);
    topBar->addWidget(precisionSpin_);
    topBar->addWidget(copyButton_);

    auto* displayCard = new QWidget(mainPanel);
    displayCard->setObjectName("displayCard");
    auto* displayLayout = new QVBoxLayout(displayCard);
    displayLayout->setContentsMargins(14, 12, 14, 12);
    displayLayout->setSpacing(6);

    relationLabel_ = new QLabel(displayCard);
    relationLabel_->setObjectName("exprPreview");
    relationLabel_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    relationLabel_->setTextInteractionFlags(Qt::TextSelectableByMouse);

    resultLabel_ = new QLabel("0", displayCard);
    resultLabel_->setObjectName("resultLabel");
    resultLabel_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    resultLabel_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    resultLabel_->setWordWrap(true);

    auto* inputRow = new QHBoxLayout();
    inputRow->setSpacing(6);

    inputEdit_ = new QLineEdit("1", displayCard);
    inputEdit_->setObjectName("exprInput");
    inputEdit_->setPlaceholderText("Enter value or expression (e.g. 2 * 12 + 6 or sqrt(2))");

    auto* clearBtn = makeButton("Clear", "clear");
    clearBtn->setFixedWidth(72);

    auto* convertBtn = makeButton("Convert", "equals");
    convertBtn->setFixedWidth(92);

    inputRow->addWidget(inputEdit_, 1);
    inputRow->addWidget(clearBtn);
    inputRow->addWidget(convertBtn);

    displayLayout->addWidget(relationLabel_);
    displayLayout->addWidget(resultLabel_);
    displayLayout->addLayout(inputRow);

    auto* selectorsCard = new QWidget(mainPanel);
    selectorsCard->setObjectName("baseCard");
    auto* selectorsLayout = new QGridLayout(selectorsCard);
    selectorsLayout->setContentsMargins(12, 10, 12, 10);
    selectorsLayout->setHorizontalSpacing(10);
    selectorsLayout->setVerticalSpacing(6);

    auto* fromLbl = new QLabel("From", selectorsCard);
    fromLbl->setObjectName("sectionTitle");
    auto* toLbl = new QLabel("To", selectorsCard);
    toLbl->setObjectName("sectionTitle");

    fromCombo_ = new QComboBox(selectorsCard);
    toCombo_ = new QComboBox(selectorsCard);

    auto* swapBtn = makeButton("Swap <->", "op");
    swapBtn->setFixedWidth(96);
    swapBtn->setMinimumHeight(32);

    selectorsLayout->addWidget(fromLbl, 0, 0);
    selectorsLayout->addWidget(toLbl, 0, 2);
    selectorsLayout->addWidget(fromCombo_, 1, 0);
    selectorsLayout->addWidget(swapBtn, 1, 1);
    selectorsLayout->addWidget(toCombo_, 1, 2);
    selectorsLayout->setColumnStretch(0, 1);
    selectorsLayout->setColumnStretch(2, 1);

    auto* tableTitle = new QLabel("All Units (click any row to set target unit)", mainPanel);
    tableTitle->setObjectName("sectionTitle");

    allUnitsTable_ = new QTableWidget(0, 3, mainPanel);
    allUnitsTable_->setHorizontalHeaderLabels({"Unit", "Symbol", "Value"});
    allUnitsTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    allUnitsTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    allUnitsTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    allUnitsTable_->verticalHeader()->setVisible(false);
    allUnitsTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    allUnitsTable_->setSelectionMode(QAbstractItemView::SingleSelection);
    allUnitsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);

    mainLayout->addLayout(topBar);
    mainLayout->addWidget(displayCard);
    mainLayout->addWidget(selectorsCard);
    mainLayout->addWidget(tableTitle);
    mainLayout->addWidget(allUnitsTable_, 1);

    auto* sidePanel = new QWidget(splitter);
    sidePanel->setMinimumWidth(220);
    auto* sideLayout = new QVBoxLayout(sidePanel);
    sideLayout->setContentsMargins(6, 0, 0, 0);
    sideLayout->setSpacing(8);

    auto* historyTitle = new QLabel("Conversion History", sidePanel);
    historyTitle->setObjectName("panelTitle");
    historyList_ = new QListWidget(sidePanel);
    auto* clearHistoryBtn = makeButton("Clear History", "util");

    sideLayout->addWidget(historyTitle);
    sideLayout->addWidget(historyList_, 1);
    sideLayout->addWidget(clearHistoryBtn);

    splitter->addWidget(mainPanel);
    splitter->addWidget(sidePanel);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({660, 260});

    connect(categoryCombo_, qOverload<int>(&QComboBox::currentIndexChanged), this, &UnitConverterWidget::onCategoryChanged);
    connect(fromCombo_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) { recalculate(false); });
    connect(toCombo_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) { recalculate(false); });
    connect(precisionSpin_, qOverload<int>(&QSpinBox::valueChanged), this, [this](int) { recalculate(false); });
    connect(inputEdit_, &QLineEdit::textChanged, this, [this](const QString&) { recalculate(false); });
    connect(inputEdit_, &QLineEdit::returnPressed, this, &UnitConverterWidget::onConvertAndLog);
    connect(convertBtn, &QPushButton::clicked, this, &UnitConverterWidget::onConvertAndLog);
    connect(clearBtn, &QPushButton::clicked, this, &UnitConverterWidget::onClearInput);
    connect(swapBtn, &QPushButton::clicked, this, &UnitConverterWidget::onSwapUnits);
    connect(copyButton_, &QPushButton::clicked, this, &UnitConverterWidget::onCopyResult);
    connect(clearHistoryBtn, &QPushButton::clicked, this, &UnitConverterWidget::onClearHistory);
    connect(historyList_, &QListWidget::itemClicked, this, &UnitConverterWidget::onHistoryItemClicked);
    connect(allUnitsTable_, &QTableWidget::cellClicked, this, &UnitConverterWidget::onTableRowClicked);

    populateUnits(0);
    recalculate(false);
}

void UnitConverterWidget::focusInput() {
    inputEdit_->setFocus();
    inputEdit_->selectAll();
}

void UnitConverterWidget::onCategoryChanged(int index) {
    populateUnits(index);
    recalculate(false);
}

void UnitConverterWidget::onSwapUnits() {
    const int fromIdx = fromCombo_->currentIndex();
    const int toIdx = toCombo_->currentIndex();
    if (fromIdx < 0 || toIdx < 0) {
        return;
    }
    const QSignalBlocker b1(fromCombo_);
    const QSignalBlocker b2(toCombo_);
    fromCombo_->setCurrentIndex(toIdx);
    toCombo_->setCurrentIndex(fromIdx);
    recalculate(false);
}

void UnitConverterWidget::onConvertAndLog() {
    recalculate(true);
    inputEdit_->selectAll();
    inputEdit_->setFocus();
}

void UnitConverterWidget::onCopyResult() {
    if (!hasResult_ || lastResultText_.isEmpty()) {
        return;
    }
    QGuiApplication::clipboard()->setText(lastResultText_);
    copyButton_->setText("Copied");
    QTimer::singleShot(1200, this, [this]() {
        copyButton_->setText("Copy");
    });
}

void UnitConverterWidget::onClearInput() {
    inputEdit_->clear();
    inputEdit_->setFocus();
}

void UnitConverterWidget::onClearHistory() {
    historyList_->clear();
    inputEdit_->setFocus();
}

void UnitConverterWidget::onHistoryItemClicked(QListWidgetItem* item) {
    if (!item) {
        return;
    }
    const int catIdx = item->data(Qt::UserRole).toInt();
    const int fromIdx = item->data(Qt::UserRole + 1).toInt();
    const int toIdx = item->data(Qt::UserRole + 2).toInt();
    const QString expr = item->data(Qt::UserRole + 3).toString();

    const QSignalBlocker bCat(categoryCombo_);
    categoryCombo_->setCurrentIndex(catIdx);
    populateUnits(catIdx);

    const QSignalBlocker bFrom(fromCombo_);
    const QSignalBlocker bTo(toCombo_);
    fromCombo_->setCurrentIndex(fromIdx);
    toCombo_->setCurrentIndex(toIdx);

    const QSignalBlocker bInput(inputEdit_);
    inputEdit_->setText(expr);

    recalculate(false);
    inputEdit_->setFocus();
}

void UnitConverterWidget::onTableRowClicked(int row, int) {
    if (row >= 0 && row < toCombo_->count()) {
        toCombo_->setCurrentIndex(row);
    }
}

void UnitConverterWidget::populateUnits(int categoryIndex) {
    const auto& cats = procalc::UnitConverter::categories();
    if (categoryIndex < 0 || static_cast<std::size_t>(categoryIndex) >= cats.size()) {
        return;
    }
    const auto& cat = cats[static_cast<std::size_t>(categoryIndex)];

    const QSignalBlocker bFrom(fromCombo_);
    const QSignalBlocker bTo(toCombo_);
    fromCombo_->clear();
    toCombo_->clear();

    for (const auto& u : cat.units) {
        const QString label = QString("%1 (%2)").arg(QString::fromStdString(u.name), QString::fromStdString(u.symbol));
        fromCombo_->addItem(label);
        toCombo_->addItem(label);
    }

    if (cat.defaultFrom < cat.units.size()) {
        fromCombo_->setCurrentIndex(static_cast<int>(cat.defaultFrom));
    }
    if (cat.defaultTo < cat.units.size()) {
        toCombo_->setCurrentIndex(static_cast<int>(cat.defaultTo));
    }
}

void UnitConverterWidget::recalculate(bool recordHistory) {
    const int catIdx = categoryCombo_->currentIndex();
    const int fromIdx = fromCombo_->currentIndex();
    const int toIdx = toCombo_->currentIndex();
    const int precision = precisionSpin_->value();

    const auto& cats = procalc::UnitConverter::categories();
    if (catIdx < 0 || static_cast<std::size_t>(catIdx) >= cats.size() || fromIdx < 0 || toIdx < 0) {
        return;
    }

    const auto& cat = cats[static_cast<std::size_t>(catIdx)];
    const QString text = inputEdit_->text().trimmed();

    try {
        relationLabel_->setText(QString::fromStdString(
            procalc::UnitConverter::describeRelation(
                static_cast<std::size_t>(catIdx),
                static_cast<std::size_t>(fromIdx),
                static_cast<std::size_t>(toIdx),
                precision)));
    } catch (const std::exception&) {
        relationLabel_->clear();
    }

    if (text.isEmpty()) {
        hasResult_ = false;
        lastResultText_.clear();
        setResultDisplay("0", false);
        allUnitsTable_->setRowCount(0);
        return;
    }

    try {
        procalc::Engine engine;
        engine.setAngleMode(procalc::AngleMode::Deg);
        const double inputVal = engine.evaluate(text.toStdString());
        if (!std::isfinite(inputVal)) {
            throw std::invalid_argument("Expression evaluated to a non-finite value");
        }

        const double converted = procalc::UnitConverter::convert(
            static_cast<std::size_t>(catIdx),
            static_cast<std::size_t>(fromIdx),
            static_cast<std::size_t>(toIdx),
            inputVal);

        const QString valueStr = QString::fromStdString(procalc::UnitConverter::formatValue(converted, precision));
        const QString fromSym = QString::fromStdString(cat.units[static_cast<std::size_t>(fromIdx)].symbol);
        const QString toSym = QString::fromStdString(cat.units[static_cast<std::size_t>(toIdx)].symbol);

        lastResultText_ = valueStr;
        hasResult_ = true;
        setResultDisplay(QString("%1 %2").arg(valueStr, toSym), false);
        refreshAllUnitsTable(catIdx, fromIdx, inputVal, precision);

        if (recordHistory) {
            const QString inputStr = QString::fromStdString(procalc::UnitConverter::formatValue(inputVal, precision));
            const QString summary = QString("%1 %2 = %3 %4").arg(inputStr, fromSym, valueStr, toSym);
            auto* item = new QListWidgetItem(summary);
            item->setData(Qt::UserRole, catIdx);
            item->setData(Qt::UserRole + 1, fromIdx);
            item->setData(Qt::UserRole + 2, toIdx);
            item->setData(Qt::UserRole + 3, text);
            historyList_->insertItem(0, item);
        }
    } catch (const std::exception& e) {
        hasResult_ = false;
        lastResultText_.clear();
        setResultDisplay(QString::fromUtf8(e.what()), true);
        allUnitsTable_->setRowCount(0);
    }
}

void UnitConverterWidget::refreshAllUnitsTable(int categoryIndex, int fromIndex, double inputValue, int precision) {
    const auto& cat = procalc::UnitConverter::categories()[static_cast<std::size_t>(categoryIndex)];
    const int count = static_cast<int>(cat.units.size());
    allUnitsTable_->setRowCount(count);

    for (int r = 0; r < count; ++r) {
        const auto& u = cat.units[static_cast<std::size_t>(r)];
        auto* nameItem = new QTableWidgetItem(QString::fromStdString(u.name));
        auto* symItem = new QTableWidgetItem(QString::fromStdString(u.symbol));
        symItem->setTextAlignment(Qt::AlignCenter);

        QString valText;
        try {
            const double val = procalc::UnitConverter::convert(
                static_cast<std::size_t>(categoryIndex),
                static_cast<std::size_t>(fromIndex),
                static_cast<std::size_t>(r),
                inputValue);
            valText = QString::fromStdString(procalc::UnitConverter::formatValue(val, precision));
        } catch (const std::exception&) {
            valText = "err";
        }
        auto* valItem = new QTableWidgetItem(valText);
        valItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        allUnitsTable_->setItem(r, 0, nameItem);
        allUnitsTable_->setItem(r, 1, symItem);
        allUnitsTable_->setItem(r, 2, valItem);
    }
}

void UnitConverterWidget::setResultDisplay(const QString& text, bool isError) {
    resultLabel_->setText(text);
    resultLabel_->setProperty("error", isError);
    resultLabel_->style()->unpolish(resultLabel_);
    resultLabel_->style()->polish(resultLabel_);
}

QPushButton* UnitConverterWidget::makeButton(const QString& label, const QString& role) {
    auto* btn = new QPushButton(label, this);
    btn->setProperty("role", role);
    btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    btn->setCursor(Qt::PointingHandCursor);
    return btn;
}
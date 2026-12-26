#include "MatrixWidget.hpp"
#include <QAbstractItemView>
#include <QClipboard>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QSpinBox>
#include <QSplitter>
#include <QStackedWidget>
#include <QStyle>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTimer>
#include <QVBoxLayout>
#include <cmath>
#include <exception>
#include <stdexcept>
#include <vector>

MatrixWidget::MatrixWidget(QWidget* parent) : QWidget(parent) {
    auto* rootLayout = new QHBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);

    auto* splitter = new QSplitter(Qt::Horizontal, this);
    rootLayout->addWidget(splitter);

    auto* mainPanel = new QWidget(splitter);
    mainPanel->setMinimumWidth(500);
    auto* mainLayout = new QVBoxLayout(mainPanel);
    mainLayout->setContentsMargins(0, 0, 10, 0);
    mainLayout->setSpacing(8);

    auto* matricesRow = new QHBoxLayout();
    matricesRow->setSpacing(10);

    auto* cardA = new QWidget(mainPanel);
    cardA->setObjectName("baseCard");
    auto* layoutA = new QVBoxLayout(cardA);
    layoutA->setContentsMargins(10, 8, 10, 8);
    layoutA->setSpacing(6);

    auto* headerA = new QHBoxLayout();
    auto* titleA = new QLabel("Matrix A", cardA);
    titleA->setObjectName("sectionTitle");
    aRowsSpin_ = createDimSpinBox(3);
    auto* xLabelA = new QLabel("x", cardA);
    aColsSpin_ = createDimSpinBox(3);
    auto* idABtn = makeButton("I", "util");
    idABtn->setFixedWidth(34);
    headerA->addWidget(titleA);
    headerA->addStretch(1);
    headerA->addWidget(aRowsSpin_);
    headerA->addWidget(xLabelA);
    headerA->addWidget(aColsSpin_);
    headerA->addWidget(idABtn);

    aTable_ = createMatrixTable(3, 3, true);
    layoutA->addLayout(headerA);
    layoutA->addWidget(aTable_, 1);

    auto* cardB = new QWidget(mainPanel);
    cardB->setObjectName("baseCard");
    auto* layoutB = new QVBoxLayout(cardB);
    layoutB->setContentsMargins(10, 8, 10, 8);
    layoutB->setSpacing(6);

    auto* headerB = new QHBoxLayout();
    auto* titleB = new QLabel("Matrix B", cardB);
    titleB->setObjectName("sectionTitle");
    bRowsSpin_ = createDimSpinBox(3);
    auto* xLabelB = new QLabel("x", cardB);
    bColsSpin_ = createDimSpinBox(3);
    auto* idBBtn = makeButton("I", "util");
    idBBtn->setFixedWidth(34);
    headerB->addWidget(titleB);
    headerB->addStretch(1);
    headerB->addWidget(bRowsSpin_);
    headerB->addWidget(xLabelB);
    headerB->addWidget(bColsSpin_);
    headerB->addWidget(idBBtn);

    bTable_ = createMatrixTable(3, 3, true);
    layoutB->addLayout(headerB);
    layoutB->addWidget(bTable_, 1);

    matricesRow->addWidget(cardA, 1);
    matricesRow->addWidget(cardB, 1);

    auto* toolsRow = new QHBoxLayout();
    toolsRow->setSpacing(8);

    auto* scalarLbl = new QLabel("k / n:", mainPanel);
    scalarInput_ = new QLineEdit("2", mainPanel);
    scalarInput_->setObjectName("exprInput");
    scalarInput_->setFixedWidth(90);

    auto* swapBtn = makeButton("Swap A <-> B", "util");
    auto* clearAllBtn = makeButton("Clear All", "clear");
    clearAllBtn->setFixedWidth(96);

    toolsRow->addWidget(scalarLbl);
    toolsRow->addWidget(scalarInput_);
    toolsRow->addStretch(1);
    toolsRow->addWidget(swapBtn);
    toolsRow->addWidget(clearAllBtn);

    auto* opsGrid = new QGridLayout();
    opsGrid->setSpacing(6);

    auto* addBtn = makeButton("A + B", "op");
    auto* subBtn = makeButton("A - B", "op");
    auto* mulBtn = makeButton("A * B", "op");
    auto* scaleBtn = makeButton("k * A", "op");
    auto* powBtn = makeButton("A^n", "op");
    auto* solveBtn = makeButton("Solve Ax = B", "equals");

    auto* transABtn = makeButton("A^T", "sci");
    auto* transBBtn = makeButton("B^T", "sci");
    auto* detBtn = makeButton("det(A)", "sci");
    auto* traceBtn = makeButton("trace(A)", "sci");
    auto* rankBtn = makeButton("rank(A)", "sci");
    auto* invBtn = makeButton("inv(A)", "sci");

    QPushButton* ops[2][6] = {
        {addBtn, subBtn, mulBtn, scaleBtn, powBtn, solveBtn},
        {transABtn, transBBtn, detBtn, traceBtn, rankBtn, invBtn}
    };

    for (int r = 0; r < 2; ++r) {
        for (int c = 0; c < 6; ++c) {
            ops[r][c]->setMinimumHeight(34);
            opsGrid->addWidget(ops[r][c], r, c);
        }
    }

    auto* resultCard = new QWidget(mainPanel);
    resultCard->setObjectName("displayCard");
    auto* resultLayout = new QVBoxLayout(resultCard);
    resultLayout->setContentsMargins(12, 10, 12, 10);
    resultLayout->setSpacing(6);

    auto* resultHeader = new QHBoxLayout();
    resultPreview_ = new QLabel("Result", resultCard);
    resultPreview_->setObjectName("exprPreview");

    useAsAButton_ = makeButton("Result -> A", "util");
    useAsAButton_->setFixedWidth(104);
    useAsAButton_->setEnabled(false);

    copyButton_ = makeButton("Copy", "util");
    copyButton_->setFixedWidth(74);

    resultHeader->addWidget(resultPreview_, 1);
    resultHeader->addWidget(useAsAButton_);
    resultHeader->addWidget(copyButton_);

    resultStack_ = new QStackedWidget(resultCard);
    scalarResultLabel_ = new QLabel("Select an operation", resultStack_);
    scalarResultLabel_->setObjectName("resultLabel");
    scalarResultLabel_->setAlignment(Qt::AlignCenter);
    scalarResultLabel_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    scalarResultLabel_->setWordWrap(true);

    resultTable_ = createMatrixTable(1, 1, false);

    resultStack_->addWidget(scalarResultLabel_);
    resultStack_->addWidget(resultTable_);
    resultStack_->setCurrentIndex(0);

    resultLayout->addLayout(resultHeader);
    resultLayout->addWidget(resultStack_, 1);

    mainLayout->addLayout(matricesRow, 3);
    mainLayout->addLayout(toolsRow);
    mainLayout->addLayout(opsGrid);
    mainLayout->addWidget(resultCard, 3);

    auto* sidePanel = new QWidget(splitter);
    sidePanel->setMinimumWidth(210);
    auto* sideLayout = new QVBoxLayout(sidePanel);
    sideLayout->setContentsMargins(6, 0, 0, 0);
    sideLayout->setSpacing(8);

    auto* historyTitle = new QLabel("Matrix History", sidePanel);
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
    splitter->setSizes({620, 240});

    connect(aRowsSpin_, qOverload<int>(&QSpinBox::valueChanged), this, &MatrixWidget::onResizeA);
    connect(aColsSpin_, qOverload<int>(&QSpinBox::valueChanged), this, &MatrixWidget::onResizeA);
    connect(bRowsSpin_, qOverload<int>(&QSpinBox::valueChanged), this, &MatrixWidget::onResizeB);
    connect(bColsSpin_, qOverload<int>(&QSpinBox::valueChanged), this, &MatrixWidget::onResizeB);

    connect(idABtn, &QPushButton::clicked, this, &MatrixWidget::onIdentityA);
    connect(idBBtn, &QPushButton::clicked, this, &MatrixWidget::onIdentityB);
    connect(swapBtn, &QPushButton::clicked, this, &MatrixWidget::onSwapMatrices);
    connect(clearAllBtn, &QPushButton::clicked, this, &MatrixWidget::onClearAll);
    connect(useAsAButton_, &QPushButton::clicked, this, &MatrixWidget::onUseResultAsA);
    connect(copyButton_, &QPushButton::clicked, this, &MatrixWidget::onCopyResult);
    connect(historyList_, &QListWidget::itemClicked, this, &MatrixWidget::onHistoryItemClicked);
    connect(clearHistoryBtn, &QPushButton::clicked, this, &MatrixWidget::onClearHistory);

    connect(addBtn, &QPushButton::clicked, this, [this]() {
        runMatrixOp("A + B", [this]() {
            return procalc::MatrixEngine::add(readMatrix(aTable_, "Matrix A"), readMatrix(bTable_, "Matrix B"));
        });
    });
    connect(subBtn, &QPushButton::clicked, this, [this]() {
        runMatrixOp("A - B", [this]() {
            return procalc::MatrixEngine::subtract(readMatrix(aTable_, "Matrix A"), readMatrix(bTable_, "Matrix B"));
        });
    });
    connect(mulBtn, &QPushButton::clicked, this, [this]() {
        runMatrixOp("A * B", [this]() {
            return procalc::MatrixEngine::multiply(readMatrix(aTable_, "Matrix A"), readMatrix(bTable_, "Matrix B"));
        });
    });
    connect(scaleBtn, &QPushButton::clicked, this, [this]() {
        runMatrixOp("k * A", [this]() {
            return procalc::MatrixEngine::scale(readMatrix(aTable_, "Matrix A"), readScalar());
        });
    });
    connect(powBtn, &QPushButton::clicked, this, [this]() {
        runMatrixOp("A^n", [this]() {
            const double val = readScalar();
            const double rounded = std::round(val);
            if (std::abs(val - rounded) > 1e-9 || rounded < -1000.0 || rounded > 1000.0) {
                throw std::invalid_argument("Exponent n must be an integer in [-1000, 1000]");
            }
            return procalc::MatrixEngine::power(readMatrix(aTable_, "Matrix A"), static_cast<int>(rounded));
        });
    });
    connect(solveBtn, &QPushButton::clicked, this, [this]() {
        runMatrixOp("Solve Ax = B", [this]() {
            return procalc::MatrixEngine::solve(readMatrix(aTable_, "Matrix A"), readMatrix(bTable_, "Matrix B"));
        });
    });
    connect(transABtn, &QPushButton::clicked, this, [this]() {
        runMatrixOp("A^T", [this]() {
            return procalc::MatrixEngine::transpose(readMatrix(aTable_, "Matrix A"));
        });
    });
    connect(transBBtn, &QPushButton::clicked, this, [this]() {
        runMatrixOp("B^T", [this]() {
            return procalc::MatrixEngine::transpose(readMatrix(bTable_, "Matrix B"));
        });
    });
    connect(invBtn, &QPushButton::clicked, this, [this]() {
        runMatrixOp("inv(A)", [this]() {
            return procalc::MatrixEngine::inverse(readMatrix(aTable_, "Matrix A"));
        });
    });
    connect(detBtn, &QPushButton::clicked, this, [this]() {
        runScalarOp("det(A)", [this]() {
            return QString::number(procalc::MatrixEngine::determinant(readMatrix(aTable_, "Matrix A")), 'g', 12);
        });
    });
    connect(traceBtn, &QPushButton::clicked, this, [this]() {
        runScalarOp("trace(A)", [this]() {
            return QString::number(procalc::MatrixEngine::trace(readMatrix(aTable_, "Matrix A")), 'g', 12);
        });
    });
    connect(rankBtn, &QPushButton::clicked, this, [this]() {
        runScalarOp("rank(A)", [this]() {
            return QString::number(procalc::MatrixEngine::rank(readMatrix(aTable_, "Matrix A")));
        });
    });
}

template <typename Fn>
void MatrixWidget::runMatrixOp(const QString& opLabel, Fn&& fn) {
    try {
        const procalc::Matrix res = fn();
        showMatrixResult(opLabel, res);
    } catch (const std::exception& e) {
        showError(opLabel, QString::fromUtf8(e.what()));
    }
}

template <typename Fn>
void MatrixWidget::runScalarOp(const QString& opLabel, Fn&& fn) {
    try {
        const QString val = fn();
        showScalarResult(opLabel, val);
    } catch (const std::exception& e) {
        showError(opLabel, QString::fromUtf8(e.what()));
    }
}

void MatrixWidget::onResizeA() {
    resizeTable(aTable_, aRowsSpin_->value(), aColsSpin_->value());
}

void MatrixWidget::onResizeB() {
    resizeTable(bTable_, bRowsSpin_->value(), bColsSpin_->value());
}

void MatrixWidget::onIdentityA() {
    const int r = aRowsSpin_->value();
    const int c = aColsSpin_->value();
    if (r != c) {
        showError("Identity A", "Matrix A must be square");
        return;
    }
    writeMatrix(aTable_, procalc::MatrixEngine::identity(static_cast<std::size_t>(r)));
}

void MatrixWidget::onIdentityB() {
    const int r = bRowsSpin_->value();
    const int c = bColsSpin_->value();
    if (r != c) {
        showError("Identity B", "Matrix B must be square");
        return;
    }
    writeMatrix(bTable_, procalc::MatrixEngine::identity(static_cast<std::size_t>(r)));
}

void MatrixWidget::onSwapMatrices() {
    auto capture = [](const QTableWidget* table) {
        std::vector<std::vector<QString>> cells(
            static_cast<std::size_t>(table->rowCount()),
            std::vector<QString>(static_cast<std::size_t>(table->columnCount()), "0"));
        for (int r = 0; r < table->rowCount(); ++r) {
            for (int c = 0; c < table->columnCount(); ++c) {
                if (const QTableWidgetItem* item = table->item(r, c)) {
                    cells[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] = item->text();
                }
            }
        }
        return cells;
    };

    auto restore = [](QTableWidget* table, const std::vector<std::vector<QString>>& cells) {
        const int rows = static_cast<int>(cells.size());
        const int cols = rows > 0 ? static_cast<int>(cells[0].size()) : 0;
        table->setRowCount(rows);
        table->setColumnCount(cols);
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                auto* item = new QTableWidgetItem(cells[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)]);
                item->setTextAlignment(Qt::AlignCenter);
                table->setItem(r, c, item);
            }
        }
    };

    const auto cellsA = capture(aTable_);
    const auto cellsB = capture(bTable_);

    const QSignalBlocker blockAR(aRowsSpin_);
    const QSignalBlocker blockAC(aColsSpin_);
    const QSignalBlocker blockBR(bRowsSpin_);
    const QSignalBlocker blockBC(bColsSpin_);

    aRowsSpin_->setValue(static_cast<int>(cellsB.size()));
    aColsSpin_->setValue(cellsB.empty() ? 0 : static_cast<int>(cellsB[0].size()));
    bRowsSpin_->setValue(static_cast<int>(cellsA.size()));
    bColsSpin_->setValue(cellsA.empty() ? 0 : static_cast<int>(cellsA[0].size()));

    restore(aTable_, cellsB);
    restore(bTable_, cellsA);
}

void MatrixWidget::onClearAll() {
    auto zeroTable = [](QTableWidget* table) {
        for (int r = 0; r < table->rowCount(); ++r) {
            for (int c = 0; c < table->columnCount(); ++c) {
                auto* item = table->item(r, c);
                if (!item) {
                    item = new QTableWidgetItem("0");
                    item->setTextAlignment(Qt::AlignCenter);
                    table->setItem(r, c, item);
                } else {
                    item->setText("0");
                }
            }
        }
    };

    zeroTable(aTable_);
    zeroTable(bTable_);
    resultPreview_->setText("Result");
    scalarResultLabel_->setText("Select an operation");
    scalarResultLabel_->setProperty("error", false);
    scalarResultLabel_->style()->unpolish(scalarResultLabel_);
    scalarResultLabel_->style()->polish(scalarResultLabel_);
    resultStack_->setCurrentIndex(0);
    hasMatrixResult_ = false;
    hasResult_ = false;
    lastResultText_.clear();
    useAsAButton_->setEnabled(false);
}

void MatrixWidget::onUseResultAsA() {
    if (!hasMatrixResult_) {
        return;
    }
    const QSignalBlocker blockR(aRowsSpin_);
    const QSignalBlocker blockC(aColsSpin_);
    aRowsSpin_->setValue(static_cast<int>(lastMatrixResult_.rows));
    aColsSpin_->setValue(static_cast<int>(lastMatrixResult_.cols));
    writeMatrix(aTable_, lastMatrixResult_);
}

void MatrixWidget::onCopyResult() {
    if (!hasResult_ || lastResultText_.isEmpty()) {
        return;
    }
    QGuiApplication::clipboard()->setText(lastResultText_);
    copyButton_->setText("Copied");
    QTimer::singleShot(1200, this, [this]() {
        copyButton_->setText("Copy");
    });
}

void MatrixWidget::onHistoryItemClicked(QListWidgetItem* item) {
    if (!item) {
        return;
    }
    const QString op = item->data(Qt::UserRole).toString();
    const QString val = item->data(Qt::UserRole + 1).toString();
    resultPreview_->setText(QString("%1 =").arg(op));
    scalarResultLabel_->setText(val);
    scalarResultLabel_->setProperty("error", false);
    scalarResultLabel_->style()->unpolish(scalarResultLabel_);
    scalarResultLabel_->style()->polish(scalarResultLabel_);
    resultStack_->setCurrentIndex(0);
    lastResultText_ = val;
    hasResult_ = true;
    hasMatrixResult_ = false;
    useAsAButton_->setEnabled(false);
}

void MatrixWidget::onClearHistory() {
    historyList_->clear();
}

QTableWidget* MatrixWidget::createMatrixTable(int rows, int cols, bool editable) {
    auto* table = new QTableWidget(rows, cols, this);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    if (editable) {
        table->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed | QAbstractItemView::AnyKeyPressed);
    } else {
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    }
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            auto* item = new QTableWidgetItem("0");
            item->setTextAlignment(Qt::AlignCenter);
            table->setItem(r, c, item);
        }
    }
    return table;
}

QSpinBox* MatrixWidget::createDimSpinBox(int defaultValue) {
    auto* box = new QSpinBox(this);
    box->setRange(1, 6);
    box->setValue(defaultValue);
    box->setFixedWidth(52);
    return box;
}

QPushButton* MatrixWidget::makeButton(const QString& label, const QString& role) {
    auto* btn = new QPushButton(label, this);
    btn->setProperty("role", role);
    btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    btn->setCursor(Qt::PointingHandCursor);
    return btn;
}

void MatrixWidget::resizeTable(QTableWidget* table, int rows, int cols) {
    const int oldRows = table->rowCount();
    const int oldCols = table->columnCount();
    table->setRowCount(rows);
    table->setColumnCount(cols);
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            if (r >= oldRows || c >= oldCols || !table->item(r, c)) {
                auto* item = new QTableWidgetItem("0");
                item->setTextAlignment(Qt::AlignCenter);
                table->setItem(r, c, item);
            }
        }
    }
}

procalc::Matrix MatrixWidget::readMatrix(const QTableWidget* table, const QString& label) const {
    const int rows = table->rowCount();
    const int cols = table->columnCount();
    procalc::Matrix m(static_cast<std::size_t>(rows), static_cast<std::size_t>(cols), 0.0);
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            const QTableWidgetItem* item = table->item(r, c);
            const QString text = item ? item->text().trimmed() : QString();
            if (text.isEmpty()) {
                m.at(static_cast<std::size_t>(r), static_cast<std::size_t>(c)) = 0.0;
                continue;
            }
            bool ok = false;
            const double val = text.toDouble(&ok);
            if (!ok || !std::isfinite(val)) {
                throw std::invalid_argument(
                    QString("Invalid number in %1 at (%2, %3)").arg(label).arg(r + 1).arg(c + 1).toStdString());
            }
            m.at(static_cast<std::size_t>(r), static_cast<std::size_t>(c)) = val;
        }
    }
    return m;
}

void MatrixWidget::writeMatrix(QTableWidget* table, const procalc::Matrix& m) {
    table->setRowCount(static_cast<int>(m.rows));
    table->setColumnCount(static_cast<int>(m.cols));
    for (std::size_t r = 0; r < m.rows; ++r) {
        for (std::size_t c = 0; c < m.cols; ++c) {
            double v = m.at(r, c);
            if (std::abs(v) < 1e-12) {
                v = 0.0;
            }
            auto* item = new QTableWidgetItem(QString::number(v, 'g', 10));
            item->setTextAlignment(Qt::AlignCenter);
            table->setItem(static_cast<int>(r), static_cast<int>(c), item);
        }
    }
}

double MatrixWidget::readScalar() const {
    const QString text = scalarInput_->text().trimmed();
    bool ok = false;
    const double val = text.toDouble(&ok);
    if (!ok || !std::isfinite(val)) {
        throw std::invalid_argument("Invalid k / n value");
    }
    return val;
}

void MatrixWidget::showMatrixResult(const QString& opLabel, const procalc::Matrix& result) {
    lastMatrixResult_ = result;
    hasMatrixResult_ = true;
    lastResultText_ = QString::fromStdString(procalc::MatrixEngine::format(result));
    hasResult_ = true;
    useAsAButton_->setEnabled(true);

    resultPreview_->setText(QString("%1 = (%2x%3)").arg(opLabel).arg(result.rows).arg(result.cols));
    writeMatrix(resultTable_, result);
    resultStack_->setCurrentIndex(1);
    addHistoryEntry(opLabel, lastResultText_);
}

void MatrixWidget::showScalarResult(const QString& opLabel, const QString& valueText) {
    hasMatrixResult_ = false;
    lastResultText_ = valueText;
    hasResult_ = true;
    useAsAButton_->setEnabled(false);

    resultPreview_->setText(QString("%1 =").arg(opLabel));
    scalarResultLabel_->setText(valueText);
    scalarResultLabel_->setProperty("error", false);
    scalarResultLabel_->style()->unpolish(scalarResultLabel_);
    scalarResultLabel_->style()->polish(scalarResultLabel_);
    resultStack_->setCurrentIndex(0);
    addHistoryEntry(opLabel, valueText);
}

void MatrixWidget::showError(const QString& opLabel, const QString& message) {
    hasMatrixResult_ = false;
    hasResult_ = false;
    lastResultText_.clear();
    useAsAButton_->setEnabled(false);

    resultPreview_->setText(opLabel);
    scalarResultLabel_->setText(message);
    scalarResultLabel_->setProperty("error", true);
    scalarResultLabel_->style()->unpolish(scalarResultLabel_);
    scalarResultLabel_->style()->polish(scalarResultLabel_);
    resultStack_->setCurrentIndex(0);
}

void MatrixWidget::addHistoryEntry(const QString& opLabel, const QString& formattedResult) {
    const QString summary = formattedResult.contains('\n')
        ? QString("%1\n%2").arg(opLabel, formattedResult)
        : QString("%1 = %2").arg(opLabel, formattedResult);
    auto* item = new QListWidgetItem(summary);
    item->setData(Qt::UserRole, opLabel);
    item->setData(Qt::UserRole + 1, formattedResult);
    historyList_->insertItem(0, item);
}
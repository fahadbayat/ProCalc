#include "GraphWidget.hpp"
#include "core/Engine.hpp"
#include <QCheckBox>
#include <QColor>
#include <QEvent>
#include <QFileDialog>
#include <QFont>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPixmap>
#include <QPushButton>
#include <QResizeEvent>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QSplitter>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <exception>
#include <functional>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

double niceStep(double range, int targetTicks) {
    if (range <= 0.0 || !std::isfinite(range) || targetTicks <= 0) {
        return 1.0;
    }
    const double rough = range / static_cast<double>(targetTicks);
    const double power = std::pow(10.0, std::floor(std::log10(rough)));
    const double norm = rough / power;
    double mult = 10.0;
    if (norm <= 1.0) {
        mult = 1.0;
    } else if (norm <= 2.0) {
        mult = 2.0;
    } else if (norm <= 5.0) {
        mult = 5.0;
    }
    return mult * power;
}

QString formatTick(double value, double step) {
    if (std::abs(value) < step * 1e-6) {
        return "0";
    }
    return QString::number(value, 'g', 6);
}

QString stripFunctionPrefix(const QString& raw) {
    QString s = raw.trimmed();
    const int eqIdx = s.indexOf('=');
    if (eqIdx > 0) {
        QString lhs = s.left(eqIdx).trimmed().toLower();
        lhs.remove(' ');
        if (lhs == "y" || lhs == "f(x)" || lhs == "g(x)" || lhs == "h(x)" ||
            lhs == "f1(x)" || lhs == "f2(x)" || lhs == "f3(x)" || lhs == "f4(x)" ||
            lhs == "y1" || lhs == "y2" || lhs == "y3" || lhs == "y4") {
            s = s.mid(eqIdx + 1).trimmed();
        }
    }
    return s;
}

}

class PlotCanvas : public QWidget {
public:
    static constexpr int kCurveCount = 4;

    struct Curve {
        QString name;
        QString expr;
        QColor color;
        bool visible = true;
        QString error;
        std::vector<std::optional<QPointF>> samples;
    };

    std::function<void()> onBoundsChanged;
    std::function<void(double, double, bool)> onCursorMoved;

    explicit PlotCanvas(QWidget* parent = nullptr) : QWidget(parent) {
        setMouseTracking(true);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setMinimumSize(400, 320);
        setCursor(Qt::CrossCursor);

        const std::array<QColor, kCurveCount> palette = {
            QColor("#3b82f6"),
            QColor("#10b981"),
            QColor("#f59e0b"),
            QColor("#f43f5e")
        };

        for (int i = 0; i < kCurveCount; ++i) {
            curves_[static_cast<std::size_t>(i)].name = QString("f%1").arg(i + 1);
            curves_[static_cast<std::size_t>(i)].color = palette[static_cast<std::size_t>(i)];
        }
    }

    QColor curveColor(int index) const {
        return curves_[static_cast<std::size_t>(index)].color;
    }

    QString setCurve(int index, const QString& rawExpr, bool visible) {
        Curve& c = curves_[static_cast<std::size_t>(index)];
        c.expr = stripFunctionPrefix(rawExpr);
        c.visible = visible;
        resampleCurve(index);
        update();
        return c.error;
    }

    void setAngleMode(procalc::AngleMode mode) {
        angleMode_ = mode;
        resampleAll();
        update();
    }

    procalc::AngleMode angleMode() const {
        return angleMode_;
    }

    void setShowGrid(bool show) {
        showGrid_ = show;
        update();
    }

    void setTraceEnabled(bool enabled) {
        traceEnabled_ = enabled;
        update();
    }

    void setBounds(double xMin, double xMax, double yMin, double yMax) {
        xMin_ = xMin;
        xMax_ = xMax;
        yMin_ = yMin;
        yMax_ = yMax;
        resampleAll();
        update();
        if (onBoundsChanged) {
            onBoundsChanged();
        }
    }

    void resetView() {
        setBounds(-10.0, 10.0, -6.0, 6.0);
    }

    void zoomBy(double factor) {
        const double cx = 0.5 * (xMin_ + xMax_);
        const double cy = 0.5 * (yMin_ + yMax_);
        const double halfW = std::clamp(0.5 * (xMax_ - xMin_) * factor, 5e-7, 5e5);
        const double halfH = std::clamp(0.5 * (yMax_ - yMin_) * factor, 5e-7, 5e5);
        setBounds(cx - halfW, cx + halfW, cy - halfH, cy + halfH);
    }

    double xMin() const { return xMin_; }
    double xMax() const { return xMax_; }
    double yMin() const { return yMin_; }
    double yMax() const { return yMax_; }

    bool evaluateAt(int index, double x, double& outY) const {
        const Curve& c = curves_[static_cast<std::size_t>(index)];
        if (c.expr.isEmpty()) {
            return false;
        }
        try {
            procalc::Engine engine;
            engine.setAngleMode(angleMode_);
            engine.setVariable("x", x);
            const double val = engine.evaluate(c.expr.toStdString());
            if (!std::isfinite(val)) {
                return false;
            }
            outY = val;
            return true;
        } catch (const std::exception&) {
            return false;
        }
    }

    QString curveError(int index) const {
        return curves_[static_cast<std::size_t>(index)].error;
    }

protected:
    void resizeEvent(QResizeEvent* event) override {
        QWidget::resizeEvent(event);
        resampleAll();
    }

    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);

        const QRectF bounds(0.5, 0.5, width() - 1.0, height() - 1.0);
        painter.setBrush(QColor("#0f131b"));
        painter.setPen(QPen(QColor("#2b3242"), 1.0));
        painter.drawRoundedRect(bounds, 8.0, 8.0);

        const QRectF plotRect = bounds.adjusted(1.0, 1.0, -1.0, -1.0);
        painter.save();
        painter.setClipRect(plotRect);

        drawGridAndAxes(painter);
        drawCurves(painter);
        drawCrosshairAndTrace(painter);

        painter.restore();
    }

    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton) {
            dragging_ = true;
            lastMousePos_ = event->position();
            setCursor(Qt::ClosedHandCursor);
        }
    }

    void mouseMoveEvent(QMouseEvent* event) override {
        const QPointF pos = event->position();
        cursorPos_ = pos;
        hasCursor_ = true;

        if (dragging_ && width() > 0 && height() > 0) {
            const QPointF delta = pos - lastMousePos_;
            lastMousePos_ = pos;

            const double dx = (delta.x() / static_cast<double>(width())) * (xMax_ - xMin_);
            const double dy = (delta.y() / static_cast<double>(height())) * (yMax_ - yMin_);

            xMin_ -= dx;
            xMax_ -= dx;
            yMin_ += dy;
            yMax_ += dy;

            if (std::abs(dx) > 0.0) {
                resampleAll();
            }
            if (onBoundsChanged) {
                onBoundsChanged();
            }
        }

        if (onCursorMoved) {
            onCursorMoved(pxToX(pos.x()), pxToY(pos.y()), true);
        }
        update();
    }

    void mouseReleaseEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton && dragging_) {
            dragging_ = false;
            setCursor(Qt::CrossCursor);
            update();
        }
    }

    void mouseDoubleClickEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton) {
            resetView();
        }
    }

    void wheelEvent(QWheelEvent* event) override {
        const int delta = event->angleDelta().y();
        if (delta == 0 || width() <= 0 || height() <= 0) {
            return;
        }
        const double factor = (delta > 0) ? 0.8 : 1.25;
        const QPointF pos = event->position();

        const double oldW = xMax_ - xMin_;
        const double oldH = yMax_ - yMin_;
        const double newW = std::clamp(oldW * factor, 1e-6, 1e6);
        const double newH = std::clamp(oldH * factor, 1e-6, 1e6);

        const double rx = pos.x() / static_cast<double>(width());
        const double ry = pos.y() / static_cast<double>(height());
        const double anchorX = pxToX(pos.x());
        const double anchorY = pxToY(pos.y());

        xMin_ = anchorX - rx * newW;
        xMax_ = xMin_ + newW;
        yMax_ = anchorY + ry * newH;
        yMin_ = yMax_ - newH;

        resampleAll();
        update();
        if (onBoundsChanged) {
            onBoundsChanged();
        }
        if (onCursorMoved) {
            onCursorMoved(pxToX(pos.x()), pxToY(pos.y()), true);
        }
    }

    void leaveEvent(QEvent*) override {
        hasCursor_ = false;
        if (onCursorMoved) {
            onCursorMoved(0.0, 0.0, false);
        }
        update();
    }

private:
    double xToPx(double x) const {
        return (x - xMin_) / (xMax_ - xMin_) * static_cast<double>(width());
    }

    double yToPx(double y) const {
        return (yMax_ - y) / (yMax_ - yMin_) * static_cast<double>(height());
    }

    double pxToX(double px) const {
        if (width() <= 0) {
            return 0.0;
        }
        return xMin_ + px / static_cast<double>(width()) * (xMax_ - xMin_);
    }

    double pxToY(double py) const {
        if (height() <= 0) {
            return 0.0;
        }
        return yMax_ - py / static_cast<double>(height()) * (yMax_ - yMin_);
    }

    void resampleAll() {
        for (int i = 0; i < kCurveCount; ++i) {
            resampleCurve(i);
        }
    }

    void resampleCurve(int index) {
        Curve& c = curves_[static_cast<std::size_t>(index)];
        c.samples.clear();
        c.error.clear();

        if (!c.visible || c.expr.isEmpty()) {
            return;
        }

        const int count = std::clamp(width(), 240, 600);
        c.samples.reserve(static_cast<std::size_t>(count + 1));

        const std::string stdExpr = c.expr.toStdString();
        procalc::Engine engine;
        engine.setAngleMode(angleMode_);

        bool anyValid = false;
        QString firstError;

        for (int s = 0; s <= count; ++s) {
            const double t = static_cast<double>(s) / static_cast<double>(count);
            const double x = xMin_ + t * (xMax_ - xMin_);
            try {
                engine.setVariable("x", x);
                const double y = engine.evaluate(stdExpr);
                if (std::isfinite(y)) {
                    c.samples.emplace_back(QPointF(x, y));
                    anyValid = true;
                } else {
                    c.samples.emplace_back(std::nullopt);
                }
            } catch (const std::exception& e) {
                if (firstError.isEmpty()) {
                    firstError = QString::fromUtf8(e.what());
                }
                c.samples.emplace_back(std::nullopt);
            }
        }

        if (!anyValid && !firstError.isEmpty()) {
            c.error = firstError;
        }
    }

    void drawGridAndAxes(QPainter& painter) const {
        const double w = static_cast<double>(width());
        const double h = static_cast<double>(height());
        const double xStep = niceStep(xMax_ - xMin_, 10);
        const double yStep = niceStep(yMax_ - yMin_, 8);
        const double xStart = std::ceil(xMin_ / xStep) * xStep;
        const double yStart = std::ceil(yMin_ / yStep) * yStep;

        if (showGrid_) {
            painter.setPen(QPen(QColor("#1c2433"), 1.0));
            int count = 0;
            for (double x = xStart; x <= xMax_ + xStep * 1e-6 && count < 200; x += xStep, ++count) {
                const double px = xToPx(x);
                painter.drawLine(QPointF(px, 0.0), QPointF(px, h));
            }
            count = 0;
            for (double y = yStart; y <= yMax_ + yStep * 1e-6 && count < 200; y += yStep, ++count) {
                const double py = yToPx(y);
                painter.drawLine(QPointF(0.0, py), QPointF(w, py));
            }
        }

        const bool xAxisVisible = (yMin_ <= 0.0 && yMax_ >= 0.0);
        const bool yAxisVisible = (xMin_ <= 0.0 && xMax_ >= 0.0);
        const double xAxisY = xAxisVisible ? yToPx(0.0) : -1.0;
        const double yAxisX = yAxisVisible ? xToPx(0.0) : -1.0;

        painter.setPen(QPen(QColor("#64748b"), 1.5));
        if (xAxisVisible) {
            painter.drawLine(QPointF(0.0, xAxisY), QPointF(w, xAxisY));
        }
        if (yAxisVisible) {
            painter.drawLine(QPointF(yAxisX, 0.0), QPointF(yAxisX, h));
        }

        QFont tickFont("Cascadia Mono", 9);
        tickFont.setStyleHint(QFont::Monospace);
        painter.setFont(tickFont);
        const QFontMetrics fm(tickFont);

        const double xLabelBaseY = xAxisVisible ? std::clamp(xAxisY + fm.ascent() + 5.0, fm.ascent() + 4.0, h - 6.0) : (h - 6.0);
        const double yLabelBaseX = yAxisVisible ? std::clamp(yAxisX + 6.0, 6.0, w - 60.0) : 6.0;

        painter.setPen(QColor("#94a3b8"));
        int count = 0;
        for (double x = xStart; x <= xMax_ + xStep * 1e-6 && count < 200; x += xStep, ++count) {
            if (std::abs(x) < xStep * 1e-6 && yAxisVisible) {
                continue;
            }
            const double px = xToPx(x);
            if (xAxisVisible) {
                painter.drawLine(QPointF(px, xAxisY - 3.0), QPointF(px, xAxisY + 3.0));
            }
            const QString label = formatTick(x, xStep);
            const int tw = fm.horizontalAdvance(label);
            const double tx = px - tw * 0.5;
            if (tx >= 2.0 && tx + tw <= w - 2.0) {
                painter.drawText(QPointF(tx, xLabelBaseY), label);
            }
        }

        count = 0;
        for (double y = yStart; y <= yMax_ + yStep * 1e-6 && count < 200; y += yStep, ++count) {
            if (std::abs(y) < yStep * 1e-6 && xAxisVisible) {
                continue;
            }
            const double py = yToPx(y);
            if (yAxisVisible) {
                painter.drawLine(QPointF(yAxisX - 3.0, py), QPointF(yAxisX + 3.0, py));
            }
            const QString label = formatTick(y, yStep);
            const double ty = py + fm.ascent() * 0.35;
            if (ty >= fm.ascent() + 2.0 && ty <= h - 4.0) {
                painter.drawText(QPointF(yLabelBaseX, ty), label);
            }
        }

        if (xAxisVisible && yAxisVisible) {
            painter.drawText(QPointF(std::clamp(yAxisX + 5.0, 4.0, w - 16.0),
                                     std::clamp(xAxisY + fm.ascent() + 4.0, fm.ascent() + 4.0, h - 6.0)),
                             "0");
        }
    }

    void drawCurves(QPainter& painter) const {
        const double yRange = yMax_ - yMin_;
        for (const Curve& c : curves_) {
            if (!c.visible || c.samples.empty()) {
                continue;
            }
            QPainterPath path;
            bool pathOpen = false;
            QPointF prevData;

            for (const auto& opt : c.samples) {
                if (!opt.has_value()) {
                    pathOpen = false;
                    continue;
                }
                const QPointF& pt = *opt;
                const bool inGuard = (pt.y() >= yMin_ - yRange * 2.0) && (pt.y() <= yMax_ + yRange * 2.0);
                if (!inGuard) {
                    pathOpen = false;
                    prevData = pt;
                    continue;
                }
                const double px = xToPx(pt.x());
                const double py = yToPx(pt.y());
                if (pathOpen && std::abs(pt.y() - prevData.y()) <= yRange * 1.8) {
                    path.lineTo(px, py);
                } else {
                    path.moveTo(px, py);
                    pathOpen = true;
                }
                prevData = pt;
            }

            painter.setPen(QPen(c.color, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            painter.setBrush(Qt::NoBrush);
            painter.drawPath(path);
        }
    }

    void drawCrosshairAndTrace(QPainter& painter) const {
        if (!hasCursor_ || dragging_) {
            return;
        }

        QPen crossPen(QColor("#475569"), 1.0, Qt::DashLine);
        painter.setPen(crossPen);
        painter.drawLine(QPointF(cursorPos_.x(), 0.0), QPointF(cursorPos_.x(), static_cast<double>(height())));
        painter.drawLine(QPointF(0.0, cursorPos_.y()), QPointF(static_cast<double>(width()), cursorPos_.y()));

        if (!traceEnabled_) {
            return;
        }

        const double cx = pxToX(cursorPos_.x());
        int bestIdx = -1;
        double bestDist = std::numeric_limits<double>::max();
        double bestY = 0.0;
        double bestPy = 0.0;

        for (int i = 0; i < kCurveCount; ++i) {
            const Curve& c = curves_[static_cast<std::size_t>(i)];
            if (!c.visible || c.expr.isEmpty()) {
                continue;
            }
            double y = 0.0;
            if (!evaluateAt(i, cx, y)) {
                continue;
            }
            const double py = yToPx(y);
            if (py < 0.0 || py > static_cast<double>(height())) {
                continue;
            }
            const double dist = std::abs(py - cursorPos_.y());
            if (dist < bestDist) {
                bestDist = dist;
                bestIdx = i;
                bestY = y;
                bestPy = py;
            }
        }

        if (bestIdx < 0) {
            return;
        }

        const Curve& hit = curves_[static_cast<std::size_t>(bestIdx)];
        const QPointF marker(cursorPos_.x(), bestPy);
        painter.setBrush(hit.color);
        painter.setPen(QPen(QColor("#f8fafc"), 1.8));
        painter.drawEllipse(marker, 5.0, 5.0);

        const QString text = QString("%1: (%2, %3)")
            .arg(hit.name, QString::number(cx, 'g', 5), QString::number(bestY, 'g', 5));

        QFont font("Cascadia Mono", 9);
        font.setStyleHint(QFont::Monospace);
        painter.setFont(font);
        const QFontMetrics fm(font);
        const double padX = 8.0;
        const double boxW = fm.horizontalAdvance(text) + padX * 2.0;
        const double boxH = fm.height() + 8.0;

        double bx = marker.x() + 12.0;
        double by = marker.y() - boxH - 10.0;
        if (bx + boxW > width() - 6.0) {
            bx = marker.x() - boxW - 12.0;
        }
        if (by < 6.0) {
            by = marker.y() + 12.0;
        }

        const QRectF pill(bx, by, boxW, boxH);
        painter.setBrush(QColor(17, 21, 29, 230));
        painter.setPen(QPen(hit.color, 1.0));
        painter.drawRoundedRect(pill, 6.0, 6.0);
        painter.setPen(QColor("#f8fafc"));
        painter.drawText(pill, Qt::AlignCenter, text);
    }

    std::array<Curve, kCurveCount> curves_{};
    procalc::AngleMode angleMode_ = procalc::AngleMode::Rad;
    bool showGrid_ = true;
    bool traceEnabled_ = true;
    double xMin_ = -10.0;
    double xMax_ = 10.0;
    double yMin_ = -6.0;
    double yMax_ = 6.0;

    bool dragging_ = false;
    bool hasCursor_ = false;
    QPointF lastMousePos_;
    QPointF cursorPos_;
};

GraphWidget::GraphWidget(QWidget* parent) : QWidget(parent) {
    auto* rootLayout = new QHBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);

    auto* splitter = new QSplitter(Qt::Horizontal, this);
    rootLayout->addWidget(splitter);

    auto* plotPanel = new QWidget(splitter);
    plotPanel->setMinimumWidth(460);
    auto* plotLayout = new QVBoxLayout(plotPanel);
    plotLayout->setContentsMargins(0, 0, 10, 0);
    plotLayout->setSpacing(8);

    auto* toolbar = new QHBoxLayout();
    toolbar->setSpacing(6);

    modeButton_ = makeButton("RAD", "util");
    modeButton_->setCheckable(true);
    modeButton_->setChecked(true);
    modeButton_->setFixedWidth(64);

    auto* zoomInBtn = makeButton("Zoom +", "util");
    zoomInBtn->setFixedWidth(74);
    auto* zoomOutBtn = makeButton("Zoom -", "util");
    zoomOutBtn->setFixedWidth(74);
    auto* resetBtn = makeButton("Reset", "util");
    resetBtn->setFixedWidth(68);

    gridButton_ = makeButton("Grid", "util");
    gridButton_->setCheckable(true);
    gridButton_->setChecked(true);
    gridButton_->setFixedWidth(60);

    traceButton_ = makeButton("Trace", "util");
    traceButton_->setCheckable(true);
    traceButton_->setChecked(true);
    traceButton_->setFixedWidth(66);

    auto* saveBtn = makeButton("Save PNG", "util");
    saveBtn->setFixedWidth(88);

    toolbar->addWidget(modeButton_);
    toolbar->addWidget(zoomInBtn);
    toolbar->addWidget(zoomOutBtn);
    toolbar->addWidget(resetBtn);
    toolbar->addWidget(gridButton_);
    toolbar->addWidget(traceButton_);
    toolbar->addStretch(1);
    toolbar->addWidget(saveBtn);

    canvas_ = new PlotCanvas(plotPanel);

    auto* boundsRow = new QHBoxLayout();
    boundsRow->setSpacing(6);

    auto makeBoundEdit = [this](const QString& text) {
        auto* edit = new QLineEdit(text, this);
        edit->setObjectName("exprInput");
        edit->setFixedWidth(70);
        edit->setAlignment(Qt::AlignCenter);
        return edit;
    };

    xMinEdit_ = makeBoundEdit("-10");
    xMaxEdit_ = makeBoundEdit("10");
    yMinEdit_ = makeBoundEdit("-6");
    yMaxEdit_ = makeBoundEdit("6");
    auto* applyBoundsBtn = makeButton("Apply", "op");
    applyBoundsBtn->setFixedWidth(66);

    cursorLabel_ = new QLabel("Cursor: —", plotPanel);
    cursorLabel_->setObjectName("cursorLabel");
    cursorLabel_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    boundsRow->addWidget(new QLabel("X:", plotPanel));
    boundsRow->addWidget(xMinEdit_);
    boundsRow->addWidget(new QLabel("to", plotPanel));
    boundsRow->addWidget(xMaxEdit_);
    boundsRow->addSpacing(8);
    boundsRow->addWidget(new QLabel("Y:", plotPanel));
    boundsRow->addWidget(yMinEdit_);
    boundsRow->addWidget(new QLabel("to", plotPanel));
    boundsRow->addWidget(yMaxEdit_);
    boundsRow->addWidget(applyBoundsBtn);
    boundsRow->addWidget(cursorLabel_, 1);

    plotLayout->addLayout(toolbar);
    plotLayout->addWidget(canvas_, 1);
    plotLayout->addLayout(boundsRow);

    auto* sidePanel = new QWidget(splitter);
    sidePanel->setMinimumWidth(260);
    auto* sideLayout = new QVBoxLayout(sidePanel);
    sideLayout->setContentsMargins(6, 0, 0, 0);

    auto* tabs = new QTabWidget(sidePanel);

    auto* funcsTab = new QWidget(tabs);
    auto* funcsLayout = new QVBoxLayout(funcsTab);
    funcsLayout->setContentsMargins(8, 8, 8, 8);
    funcsLayout->setSpacing(6);

    const std::array<QString, kCurveCount> defaults = {"sin(x)", "cos(x)", "", ""};

    for (int i = 0; i < kCurveCount; ++i) {
        auto* rowCard = new QWidget(funcsTab);
        rowCard->setObjectName("baseCard");
        auto* rowLayout = new QVBoxLayout(rowCard);
        rowLayout->setContentsMargins(8, 6, 8, 6);
        rowLayout->setSpacing(4);

        auto* top = new QHBoxLayout();
        top->setSpacing(6);

        auto* swatch = new QLabel(rowCard);
        swatch->setFixedSize(10, 10);
        swatch->setStyleSheet(QString("background-color: %1; border-radius: 5px;")
            .arg(canvas_->curveColor(i).name()));

        auto* check = new QCheckBox(QString("f%1(x)").arg(i + 1), rowCard);
        check->setChecked(!defaults[static_cast<std::size_t>(i)].isEmpty());

        auto* edit = new QLineEdit(defaults[static_cast<std::size_t>(i)], rowCard);
        edit->setObjectName("exprInput");
        edit->setPlaceholderText("e.g. x^2 - 2");
        edit->installEventFilter(this);

        top->addWidget(swatch);
        top->addWidget(check);
        top->addWidget(edit, 1);

        auto* errLbl = new QLabel(rowCard);
        errLbl->setObjectName("errorHint");
        errLbl->setWordWrap(true);
        errLbl->hide();

        rowLayout->addLayout(top);
        rowLayout->addWidget(errLbl);
        funcsLayout->addWidget(rowCard);

        visChecks_[static_cast<std::size_t>(i)] = check;
        exprEdits_[static_cast<std::size_t>(i)] = edit;
        errorLabels_[static_cast<std::size_t>(i)] = errLbl;

        connect(edit, &QLineEdit::returnPressed, this, [this, i]() {
            if (!exprEdits_[static_cast<std::size_t>(i)]->text().trimmed().isEmpty()) {
                visChecks_[static_cast<std::size_t>(i)]->setChecked(true);
            }
            plotSlot(i);
        });
        connect(check, &QCheckBox::toggled, this, [this, i]() {
            plotSlot(i);
        });
    }

    auto* actionRow = new QHBoxLayout();
    actionRow->setSpacing(6);
    auto* plotBtn = makeButton("Plot All", "equals");
    plotBtn->setMinimumHeight(34);
    auto* clearBtn = makeButton("Clear All", "clear");
    clearBtn->setMinimumHeight(34);
    actionRow->addWidget(plotBtn, 2);
    actionRow->addWidget(clearBtn, 1);
    funcsLayout->addLayout(actionRow);

    auto* presetTitle = new QLabel("Quick Presets", funcsTab);
    presetTitle->setObjectName("sectionTitle");
    funcsLayout->addWidget(presetTitle);

    auto* presetGrid = new QGridLayout();
    presetGrid->setSpacing(5);
    const char* presets[2][4] = {
        {"sin(x)", "cos(x)", "tan(x)", "1/x"},
        {"x^2", "x^3 - x", "sqrt(x)", "exp(-x^2)"}
    };
    for (int r = 0; r < 2; ++r) {
        for (int c = 0; c < 4; ++c) {
            const QString expr = QString::fromLatin1(presets[r][c]);
            auto* pBtn = makeButton(expr, "sci");
            pBtn->setMinimumHeight(28);
            presetGrid->addWidget(pBtn, r, c);
            connect(pBtn, &QPushButton::clicked, this, [this, expr]() {
                applyPreset(expr);
            });
        }
    }
    funcsLayout->addLayout(presetGrid);

    auto* hintLbl = new QLabel("Drag to pan, scroll to zoom, double-click to reset view. Supports y = ... or f(x) = ... prefixes.", funcsTab);
    hintLbl->setObjectName("exprPreview");
    hintLbl->setWordWrap(true);
    funcsLayout->addWidget(hintLbl);
    funcsLayout->addStretch(1);

    auto* tableTab = new QWidget(tabs);
    auto* tableLayout = new QVBoxLayout(tableTab);
    tableLayout->setContentsMargins(8, 8, 8, 8);
    tableLayout->setSpacing(6);

    auto* rangeRow = new QGridLayout();
    rangeRow->setSpacing(5);
    tableFromEdit_ = new QLineEdit("-5", tableTab);
    tableFromEdit_->setObjectName("exprInput");
    tableToEdit_ = new QLineEdit("5", tableTab);
    tableToEdit_->setObjectName("exprInput");
    tableStepEdit_ = new QLineEdit("1", tableTab);
    tableStepEdit_->setObjectName("exprInput");

    rangeRow->addWidget(new QLabel("From", tableTab), 0, 0);
    rangeRow->addWidget(new QLabel("To", tableTab), 0, 1);
    rangeRow->addWidget(new QLabel("Step", tableTab), 0, 2);
    rangeRow->addWidget(tableFromEdit_, 1, 0);
    rangeRow->addWidget(tableToEdit_, 1, 1);
    rangeRow->addWidget(tableStepEdit_, 1, 2);

    auto* genBtn = makeButton("Generate Table", "op");
    genBtn->setMinimumHeight(32);

    tableWidget_ = new QTableWidget(0, kCurveCount + 1, tableTab);
    tableWidget_->setHorizontalHeaderLabels({"x", "f1", "f2", "f3", "f4"});
    tableWidget_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tableWidget_->setEditTriggers(QAbstractItemView::NoEditTriggers);

    tableLayout->addLayout(rangeRow);
    tableLayout->addWidget(genBtn);
    tableLayout->addWidget(tableWidget_, 1);

    tabs->addTab(funcsTab, "Functions");
    tabs->addTab(tableTab, "Table");
    sideLayout->addWidget(tabs);

    splitter->addWidget(plotPanel);
    splitter->addWidget(sidePanel);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);
    splitter->setSizes({640, 300});

    canvas_->onBoundsChanged = [this]() {
        syncBoundsInputs();
    };
    canvas_->onCursorMoved = [this](double x, double y, bool inside) {
        updateCursorReadout(x, y, inside);
    };

    connect(modeButton_, &QPushButton::toggled, this, [this](bool isRad) {
        canvas_->setAngleMode(isRad ? procalc::AngleMode::Rad : procalc::AngleMode::Deg);
        modeButton_->setText(isRad ? "RAD" : "DEG");
        for (int i = 0; i < kCurveCount; ++i) {
            const QString err = canvas_->curveError(i);
            errorLabels_[static_cast<std::size_t>(i)]->setText(err);
            errorLabels_[static_cast<std::size_t>(i)]->setVisible(!err.isEmpty());
        }
    });
    connect(zoomInBtn, &QPushButton::clicked, this, [this]() { canvas_->zoomBy(0.75); });
    connect(zoomOutBtn, &QPushButton::clicked, this, [this]() { canvas_->zoomBy(1.3333333); });
    connect(resetBtn, &QPushButton::clicked, this, &GraphWidget::onResetView);
    connect(gridButton_, &QPushButton::toggled, this, [this](bool on) { canvas_->setShowGrid(on); });
    connect(traceButton_, &QPushButton::toggled, this, [this](bool on) { canvas_->setTraceEnabled(on); });
    connect(saveBtn, &QPushButton::clicked, this, &GraphWidget::onSavePng);
    connect(applyBoundsBtn, &QPushButton::clicked, this, &GraphWidget::onApplyBounds);
    connect(xMinEdit_, &QLineEdit::returnPressed, this, &GraphWidget::onApplyBounds);
    connect(xMaxEdit_, &QLineEdit::returnPressed, this, &GraphWidget::onApplyBounds);
    connect(yMinEdit_, &QLineEdit::returnPressed, this, &GraphWidget::onApplyBounds);
    connect(yMaxEdit_, &QLineEdit::returnPressed, this, &GraphWidget::onApplyBounds);
    connect(plotBtn, &QPushButton::clicked, this, &GraphWidget::onPlotAll);
    connect(clearBtn, &QPushButton::clicked, this, &GraphWidget::onClearAll);
    connect(genBtn, &QPushButton::clicked, this, &GraphWidget::onGenerateTable);

    onPlotAll();
    syncBoundsInputs();
}

void GraphWidget::focusInput() {
    exprEdits_[static_cast<std::size_t>(activeSlot_)]->setFocus();
}

bool GraphWidget::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::FocusIn) {
        for (int i = 0; i < kCurveCount; ++i) {
            if (watched == exprEdits_[static_cast<std::size_t>(i)]) {
                activeSlot_ = i;
                break;
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

void GraphWidget::onPlotAll() {
    for (int i = 0; i < kCurveCount; ++i) {
        plotSlot(i);
    }
}

void GraphWidget::onClearAll() {
    for (int i = 0; i < kCurveCount; ++i) {
        const QSignalBlocker b(visChecks_[static_cast<std::size_t>(i)]);
        exprEdits_[static_cast<std::size_t>(i)]->clear();
        visChecks_[static_cast<std::size_t>(i)]->setChecked(false);
        errorLabels_[static_cast<std::size_t>(i)]->clear();
        errorLabels_[static_cast<std::size_t>(i)]->hide();
        canvas_->setCurve(i, "", false);
    }
    tableWidget_->setRowCount(0);
    activeSlot_ = 0;
    exprEdits_[0]->setFocus();
}

void GraphWidget::onApplyBounds() {
    bool ok1 = false;
    bool ok2 = false;
    bool ok3 = false;
    bool ok4 = false;
    const double xMin = xMinEdit_->text().trimmed().toDouble(&ok1);
    const double xMax = xMaxEdit_->text().trimmed().toDouble(&ok2);
    const double yMin = yMinEdit_->text().trimmed().toDouble(&ok3);
    const double yMax = yMaxEdit_->text().trimmed().toDouble(&ok4);

    if (!ok1 || !ok2 || !ok3 || !ok4 ||
        !std::isfinite(xMin) || !std::isfinite(xMax) ||
        !std::isfinite(yMin) || !std::isfinite(yMax) ||
        xMax - xMin < 1e-6 || yMax - yMin < 1e-6 ||
        xMax - xMin > 1e6 || yMax - yMin > 1e6) {
        QMessageBox::warning(this, "Invalid Bounds", "Require finite X min < X max and Y min < Y max (span between 1e-6 and 1e6).");
        syncBoundsInputs();
        return;
    }

    canvas_->setBounds(xMin, xMax, yMin, yMax);
}

void GraphWidget::onResetView() {
    canvas_->resetView();
}

void GraphWidget::onSavePng() {
    const QString path = QFileDialog::getSaveFileName(this, "Save Graph Image", "procalc_graph.png", "PNG Images (*.png)");
    if (path.isEmpty()) {
        return;
    }
    const qreal dpr = canvas_->devicePixelRatioF();
    QPixmap pixmap(static_cast<int>(std::ceil(canvas_->width() * dpr)),
                   static_cast<int>(std::ceil(canvas_->height() * dpr)));
    pixmap.setDevicePixelRatio(dpr);
    canvas_->render(&pixmap);
    if (!pixmap.save(path, "PNG")) {
        QMessageBox::warning(this, "Export Failed", "Could not save image file.");
    }
}

void GraphWidget::onGenerateTable() {
    bool okFrom = false;
    bool okTo = false;
    bool okStep = false;
    const double from = tableFromEdit_->text().trimmed().toDouble(&okFrom);
    const double to = tableToEdit_->text().trimmed().toDouble(&okTo);
    const double step = tableStepEdit_->text().trimmed().toDouble(&okStep);

    if (!okFrom || !okTo || !okStep ||
        !std::isfinite(from) || !std::isfinite(to) || !std::isfinite(step) ||
        step <= 0.0 || from > to) {
        QMessageBox::warning(this, "Invalid Table Range", "Step must be positive and From must be <= To.");
        return;
    }

    const int rawRows = static_cast<int>(std::floor((to - from) / step + 1e-9)) + 1;
    const int rows = std::clamp(rawRows, 0, 500);
    tableWidget_->setRowCount(rows);

    for (int r = 0; r < rows; ++r) {
        const double x = from + static_cast<double>(r) * step;
        auto* xItem = new QTableWidgetItem(QString::number(x, 'g', 6));
        xItem->setTextAlignment(Qt::AlignCenter);
        tableWidget_->setItem(r, 0, xItem);

        for (int c = 0; c < kCurveCount; ++c) {
            QString text = "-";
            if (visChecks_[static_cast<std::size_t>(c)]->isChecked()) {
                double y = 0.0;
                if (canvas_->evaluateAt(c, x, y)) {
                    text = QString::number(y, 'g', 6);
                } else {
                    text = "undef";
                }
            }
            auto* item = new QTableWidgetItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            tableWidget_->setItem(r, c + 1, item);
        }
    }
}

void GraphWidget::plotSlot(int index) {
    const QString expr = exprEdits_[static_cast<std::size_t>(index)]->text();
    const bool visible = visChecks_[static_cast<std::size_t>(index)]->isChecked();
    const QString err = canvas_->setCurve(index, expr, visible);
    errorLabels_[static_cast<std::size_t>(index)]->setText(err);
    errorLabels_[static_cast<std::size_t>(index)]->setVisible(!err.isEmpty());
}

void GraphWidget::syncBoundsInputs() {
    const QSignalBlocker b1(xMinEdit_);
    const QSignalBlocker b2(xMaxEdit_);
    const QSignalBlocker b3(yMinEdit_);
    const QSignalBlocker b4(yMaxEdit_);
    xMinEdit_->setText(QString::number(canvas_->xMin(), 'g', 6));
    xMaxEdit_->setText(QString::number(canvas_->xMax(), 'g', 6));
    yMinEdit_->setText(QString::number(canvas_->yMin(), 'g', 6));
    yMaxEdit_->setText(QString::number(canvas_->yMax(), 'g', 6));
}

void GraphWidget::applyPreset(const QString& expr) {
    exprEdits_[static_cast<std::size_t>(activeSlot_)]->setText(expr);
    visChecks_[static_cast<std::size_t>(activeSlot_)]->setChecked(true);
    plotSlot(activeSlot_);
    exprEdits_[static_cast<std::size_t>(activeSlot_)]->setFocus();
}

void GraphWidget::updateCursorReadout(double x, double y, bool inside) {
    if (!inside) {
        cursorLabel_->setText("Cursor: —");
        return;
    }
    cursorLabel_->setText(QString("Cursor: (%1, %2)")
        .arg(QString::number(x, 'g', 5), QString::number(y, 'g', 5)));
}

QPushButton* GraphWidget::makeButton(const QString& label, const QString& role) {
    auto* btn = new QPushButton(label, this);
    btn->setProperty("role", role);
    btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    btn->setCursor(Qt::PointingHandCursor);
    return btn;
}
#include "StoryPlayer.h"
#include "StoryMusic.h"
#include "Theme.h"

#include <QCoreApplication>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QFrame>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPen>
#include <QPixmap>
#include <QPolygon>
#include <QtMath>
#include <QPushButton>
#include <QRegularExpression>
#include <QResizeEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QSize>
#include <QSet>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

namespace {

const char *kChromeBtn =
    "QPushButton { background: rgba(10,12,14,200); color: #f2f4f0; border: 1px solid #2a3230;"
    " padding: 4px 14px; border-radius: 4px; }"
    "QPushButton:hover { border-color: #d2ff48; color: #d2ff48; }";

const char *kModeOn =
    "QPushButton { background: #d2ff48; color: #111411; border: none;"
    " padding: 4px 16px; border-radius: 3px; font-weight: bold; }";

const char *kModeOff =
    "QPushButton { background: transparent; color: #d1d1d1; border: none;"
    " padding: 4px 16px; border-radius: 3px; }"
    "QPushButton:hover { color: #d2ff48; }";

const char *kIconRail =
    "QPushButton { background: rgba(10,12,14,210); color: #f2f4f0; border: 1px solid #2a3230;"
    " padding: 0; border-radius: 8px; outline: none; }"
    "QPushButton:hover { border-color: #d2ff48; }"
    "QPushButton:focus { border: 1px solid #2a3230; outline: none; }"
    "QPushButton:focus:hover { border-color: #d2ff48; }";

const char *kIconRailOn =
    "QPushButton { background: #d2ff48; color: #111411; border: 1px solid #d2ff48;"
    " padding: 0; border-radius: 8px; }"
    "QPushButton:hover { background: #d2ff48; }";

const char *kIconReveal =
    "QPushButton { background: rgba(10,12,14,180); color: #d2ff48; border: 2px solid #d2ff48;"
    " padding: 0; border-radius: 8px; }"
    "QPushButton:hover { background: rgba(10,12,14,220); }";

const char *kSpeedBtn =
    "QPushButton { background: rgba(10,12,14,210); color: #f2f4f0; border: 1px solid #2a3230;"
    " padding: 0; border-radius: 8px; }"
    "QPushButton:hover { color: #d2ff48; border-color: #d2ff48; }";

const char *kSpeedOn =
    "QPushButton { background: #d2ff48; color: #111411; border: 1px solid #d2ff48;"
    " padding: 0; border-radius: 8px; font-weight: bold; }";

const char *kChapterBtn =
    "QPushButton { background: rgba(10,12,14,200); color: #f2f4f0; border: 1px solid #2a3230;"
    " padding: 0; border-radius: 4px; }"
    "QPushButton:hover { border-color: #d2ff48; }"
    "QPushButton:disabled { background: rgba(10,12,14,140); border-color: #222826; }";

const char *kProgressIdle =
    "QPushButton { background: transparent; color: rgba(209,209,209,210); border: none;"
    " text-align: left; padding: 0 8px; border-radius: 4px; }"
    "QPushButton:hover { color: #f2f4f0; }";

const char *kProgressEnd =
    "QPushButton { background: rgba(10,12,14,210); color: #d2ff48; border: 1px solid #d2ff48;"
    " text-align: left; padding: 0 10px; border-radius: 4px; }"
    "QPushButton:hover { background: rgba(18,22,16,230); }";

const char *kIndexPanel =
    "QFrame#chapterIndexPanel { background: rgba(10,12,14,236); border: 1px solid #2a3230; border-radius: 8px; }";

const char *kIndexRow =
    "QPushButton { background: rgba(16,18,18,200); color: #f2f4f0; border: 1px solid #2a3230;"
    " text-align: left; padding: 6px 10px; border-radius: 4px; }"
    "QPushButton:hover { border-color: #d2ff48; color: #d2ff48; }";

const char *kIndexCurrent =
    "QPushButton { background: rgba(42,52,24,200); color: #d2ff48; border: 1px solid #3a4a20;"
    " text-align: left; padding: 6px 10px; border-radius: 4px; }";

const char *kIndexNextList =
    "QPushButton { background: rgba(210,255,72,36); color: #f2f4f0; border: 1px solid #d2ff48;"
    " text-align: left; padding: 6px 10px; border-radius: 4px; }"
    "QPushButton:hover { background: rgba(210,255,72,70); }";

const char *kIndexNextHero =
    "QPushButton { background: #d2ff48; color: #111411; border: 1px solid #d2ff48;"
    " text-align: left; padding: 10px 12px; border-radius: 6px; font-weight: bold; }"
    "QPushButton:hover { background: #e2ff78; }";

QIcon chapterArrowIcon(bool left)
{
    auto pix = [left](const QColor &col) {
        const int s = 32;
        QPixmap pm(s, s);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(Qt::NoPen);
        p.setBrush(col);
        const int cx = s / 2;
        const int cy = s / 2;
        QPolygon tri;
        if (left)
            tri << QPoint(cx + 7, cy - 10) << QPoint(cx + 7, cy + 10) << QPoint(cx - 9, cy);
        else
            tri << QPoint(cx - 7, cy - 10) << QPoint(cx - 7, cy + 10) << QPoint(cx + 9, cy);
        p.drawPolygon(tri);
        p.end();
        return pm;
    };
    QIcon icon;
    icon.addPixmap(pix(QColor(0xF2, 0xF4, 0xF0)), QIcon::Normal);
    icon.addPixmap(pix(QColor(0xD2, 0xFF, 0x48)), QIcon::Active);
    icon.addPixmap(pix(QColor(0x5A, 0x62, 0x5C)), QIcon::Disabled);
    return icon;
}

enum class RailGlyph {
    FullscreenExpand,
    FullscreenExit,
    AutoLoop,
    MusicNote,
    MusicMute,
    UiWindow
};

QPixmap railGlyphPixmap(RailGlyph g, const QColor &col)
{
    const int s = 72;
    QPixmap pm(s, s);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.scale(s / 36.0, s / 36.0);

    auto stroke = [&](qreal w = 2.3) {
        QPen pen(col, w, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin);
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
    };

    switch (g) {
    case RailGlyph::FullscreenExpand: {
        stroke(2.4);
        const qreal x0 = 8, y0 = 8, x1 = 28, y1 = 28, arm = 6;
        p.drawLine(QPointF(x0, y0 + arm), QPointF(x0, y0));
        p.drawLine(QPointF(x0, y0), QPointF(x0 + arm, y0));
        p.drawLine(QPointF(x1 - arm, y0), QPointF(x1, y0));
        p.drawLine(QPointF(x1, y0), QPointF(x1, y0 + arm));
        p.drawLine(QPointF(x0, y1 - arm), QPointF(x0, y1));
        p.drawLine(QPointF(x0, y1), QPointF(x0 + arm, y1));
        p.drawLine(QPointF(x1 - arm, y1), QPointF(x1, y1));
        p.drawLine(QPointF(x1, y1), QPointF(x1, y1 - arm));
        break;
    }
    case RailGlyph::FullscreenExit: {
        stroke(2.4);
        // Keep the four L's in the corners so they read as inward brackets, not a plus.
        const qreal x0 = 8, y0 = 8, x1 = 28, y1 = 28, arm = 5.2;
        p.drawLine(QPointF(x0, y0 + arm), QPointF(x0 + arm, y0 + arm));
        p.drawLine(QPointF(x0 + arm, y0), QPointF(x0 + arm, y0 + arm));
        p.drawLine(QPointF(x1, y0 + arm), QPointF(x1 - arm, y0 + arm));
        p.drawLine(QPointF(x1 - arm, y0), QPointF(x1 - arm, y0 + arm));
        p.drawLine(QPointF(x0, y1 - arm), QPointF(x0 + arm, y1 - arm));
        p.drawLine(QPointF(x0 + arm, y1), QPointF(x0 + arm, y1 - arm));
        p.drawLine(QPointF(x1, y1 - arm), QPointF(x1 - arm, y1 - arm));
        p.drawLine(QPointF(x1 - arm, y1), QPointF(x1 - arm, y1 - arm));
        break;
    }
    case RailGlyph::AutoLoop: {
        QPen pen(col, 2.3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
        const QRectF box(9, 9, 18, 18);
        const qreal startDeg = 10;
        const qreal spanDeg = -280;
        p.drawArc(box, int(startDeg * 16), int(spanDeg * 16));
        const qreal endDeg = startDeg + spanDeg;
        const qreal cx = 18, cy = 18, r = 9;
        const qreal rad = qDegreesToRadians(endDeg);
        const QPointF tip(cx + r * std::cos(rad), cy - r * std::sin(rad));
        const QPointF dir(std::sin(rad), std::cos(rad));
        const QPointF n(-dir.y(), dir.x());
        const qreal ah = 5.6, aw = 3.5;
        QPolygonF head;
        head << tip << (tip - dir * ah + n * aw) << (tip - dir * ah - n * aw);
        p.setPen(Qt::NoPen);
        p.setBrush(col);
        p.drawPolygon(head);
        break;
    }
    case RailGlyph::MusicNote:
    case RailGlyph::MusicMute: {
        p.save();
        p.translate(14.4, 23.6);
        p.rotate(-22);
        p.setPen(Qt::NoPen);
        p.setBrush(col);
        p.drawEllipse(QRectF(-6.3, -4.2, 12.6, 8.4));
        p.restore();
        QPen stem(col, 2.0, Qt::SolidLine, Qt::FlatCap);
        p.setPen(stem);
        p.drawLine(QPointF(19.9, 22.2), QPointF(19.9, 8.0));
        QPainterPath flag;
        flag.moveTo(19.9, 8.0);
        flag.cubicTo(27.0, 9.2, 28.8, 13.2, 26.2, 18.0);
        flag.cubicTo(24.0, 14.0, 21.6, 11.8, 19.9, 12.4);
        flag.closeSubpath();
        p.setPen(Qt::NoPen);
        p.setBrush(col);
        p.drawPath(flag);
        if (g == RailGlyph::MusicMute) {
            p.setPen(QPen(col, 2.5, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(QPointF(8.5, 27.4), QPointF(27.5, 8.6));
        }
        break;
    }
    case RailGlyph::UiWindow: {
        p.setPen(QPen(col, 2.1, Qt::SolidLine, Qt::SquareCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(QRectF(9, 9, 18, 18), 3.0, 3.0);
        p.setPen(QPen(col, 2.1, Qt::SolidLine, Qt::FlatCap));
        p.drawLine(QPointF(9.2, 13.6), QPointF(26.8, 13.6));
        break;
    }
    }
    p.end();
    return pm;
}

void styleIconButton(QPushButton *b, RailGlyph g, bool limeOn, bool reveal = false)
{
    if (!b)
        return;
    const QColor col = limeOn ? QColor(0x11, 0x14, 0x11)
                     : (reveal ? QColor(0xD2, 0xFF, 0x48) : QColor(0xF2, 0xF4, 0xF0));
    b->setText(QString());
    b->setIcon(QIcon(railGlyphPixmap(g, col)));
    b->setIconSize(QSize(22, 22));
    b->setStyleSheet(QString::fromUtf8(limeOn ? kIconRailOn : (reveal ? kIconReveal : kIconRail)));
}


QRegularExpression cmdRe()
{
    static const QRegularExpression re(
        QString::fromUtf8(R"re(^\[([A-Za-z_][\w.]*)\s*(?:\((.*)\))?\s*\](.*)$)re"));
    return re;
}

QRegularExpression nameCmdRe()
{
    static const QRegularExpression re(
        QString::fromUtf8(R"re(^\[name\s*=\s*"((?:\\.|[^"])*)"\s*\]\s*(.*)$)re"),
        QRegularExpression::CaseInsensitiveOption);
    return re;
}

QRegularExpression attrRe()
{
    static const QRegularExpression re(
        QString::fromUtf8(R"re(([A-Za-z_]\w*)\s*=\s*("(?:\\.|[^"])*"|'(?:\\.|[^'])*'|[^,\s)]+))re"));
    return re;
}

QHash<QString, QString> parseAttrs(const QString &s)
{
    QHash<QString, QString> out;
    if (s.isEmpty())
        return out;
    auto it = attrRe().globalMatch(s);
    while (it.hasNext()) {
        const auto m = it.next();
        QString v = m.captured(2);
        if ((v.startsWith(QLatin1Char('"')) && v.endsWith(QLatin1Char('"')))
            || (v.startsWith(QLatin1Char('\'')) && v.endsWith(QLatin1Char('\''))))
            v = v.mid(1, v.size() - 2);
        out.insert(m.captured(1).toLower(), v);
    }
    return out;
}

void drawCover(QPainter *p, const QPixmap &pm, const QRect &box)
{
    if (pm.isNull() || box.isEmpty())
        return;
    const QSize scaled = pm.size().scaled(box.size(), Qt::KeepAspectRatioByExpanding);
    const QPoint topLeft(box.center().x() - scaled.width() / 2,
                         box.center().y() - scaled.height() / 2);
    p->drawPixmap(QRect(topLeft, scaled), pm);
}

} // namespace

class TranscriptView : public QWidget
{
public:
    struct Line {
        QString speaker;
        QString text;
        int beat = -1;
    };
    std::function<void(int)> onJump;

    explicit TranscriptView(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setStyleSheet(QStringLiteral("background: transparent;"));
    }

    void setLines(const QVector<Line> &lines, int currentBeat)
    {
        m_lines = lines;
        m_current = currentBeat;
        relayout();
        update();
    }

    void setCurrentBeat(int currentBeat)
    {
        if (m_current == currentBeat)
            return;
        m_current = currentBeat;
        m_currentRow = -1;
        for (int i = 0; i < m_lines.size(); ++i) {
            if (m_lines.at(i).beat == m_current) {
                m_currentRow = i;
                break;
            }
        }
        update();
    }

    int currentY() const
    {
        if (m_currentRow >= 0 && m_currentRow < m_rowRects.size())
            return m_rowRects.at(m_currentRow).top();
        return 0;
    }

    int beatAtY(int y) const
    {
        if (m_lines.isEmpty() || m_rowRects.isEmpty())
            return -1;
        if (y <= m_rowRects.first().top())
            return m_lines.first().beat;
        for (int i = 0; i < m_rowRects.size() && i < m_lines.size(); ++i) {
            const QRect &r = m_rowRects.at(i);
            if (y < r.bottom() || i == m_rowRects.size() - 1)
                return m_lines.at(i).beat;
        }
        return m_lines.last().beat;
    }

    QSize sizeHint() const override { return m_size; }
    QSize minimumSizeHint() const override { return m_size; }

protected:
    void resizeEvent(QResizeEvent *) override { relayout(); }
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);
        const QFont nameFont = Theme::uiFont(8, true);
        const QFont bodyFont = Theme::uiFont(10);
        for (int i = 0; i < m_lines.size() && i < m_rowRects.size(); ++i) {
            const Line &ln = m_lines.at(i);
            const QRect row = m_rowRects.at(i);
            const bool on = (ln.beat == m_current);
            if (on) {
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(0x2A, 0x34, 0x18, 220));
                p.drawRoundedRect(row.adjusted(0, 1, 0, -1), 3, 3);
                p.setBrush(QColor(0xD2, 0xFF, 0x48));
                p.drawRect(QRect(row.left(), row.top() + 4, 3, row.height() - 8));
            }
            int y = row.top() + 6;
            if (!ln.speaker.isEmpty()) {
                p.setFont(nameFont);
                p.setPen(on ? QColor(0xD2, 0xFF, 0x48) : QColor(0x96, 0x9E, 0x98));
                p.drawText(row.left() + 14, y, row.width() - 22, 16,
                           Qt::AlignLeft | Qt::AlignVCenter, ln.speaker);
                y += 18;
            }
            p.setFont(bodyFont);
            p.setPen(on ? QColor(0xF2, 0xF4, 0xF0) : QColor(0xC4, 0xCC, 0xC6));
            p.drawText(QRect(row.left() + 14, y, row.width() - 22, row.bottom() - y - 4),
                       Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, ln.text);
        }
    }
    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() != Qt::LeftButton)
            return;
        for (int i = 0; i < m_rowRects.size() && i < m_lines.size(); ++i) {
            if (m_rowRects.at(i).contains(event->pos())) {
                if (onJump)
                    onJump(m_lines.at(i).beat);
                return;
            }
        }
    }

private:
    void relayout()
    {
        m_rowRects.clear();
        m_currentRow = -1;
        const int w = qMax(120, width());
        const QFont nameFont = Theme::uiFont(8, true);
        const QFont bodyFont = Theme::uiFont(10);
        const QFontMetrics nfm(nameFont);
        const QFontMetrics bfm(bodyFont);
        int y = 4;
        const int inner = w - 36;
        for (int i = 0; i < m_lines.size(); ++i) {
            const Line &ln = m_lines.at(i);
            int h = 10;
            if (!ln.speaker.isEmpty())
                h += nfm.height() + 2;
            const QRect br = bfm.boundingRect(0, 0, qMax(40, inner), 4000,
                                              Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, ln.text);
            h += br.height() + 8;
            if (ln.beat == m_current)
                m_currentRow = i;
            m_rowRects.push_back(QRect(4, y, w - 8, h));
            y += h + 4;
        }
        m_size = QSize(w, qMax(y + 8, 40));
        setMinimumHeight(m_size.height());
        updateGeometry();
    }

    QVector<Line> m_lines;
    QVector<QRect> m_rowRects;
    int m_current = -1;
    int m_currentRow = -1;
    QSize m_size{200, 40};
};

// ---------------------------------------------------------------------------
// StoryStage
// ---------------------------------------------------------------------------

StoryStage::StoryStage(QWidget *parent)
    : QWidget(parent)
{
    setCursor(Qt::PointingHandCursor);
}

void StoryStage::setView(View view)
{
    if (m_view == view)
        return;
    m_view = view;
    update();
}

void StoryStage::setPaintChrome(bool on)
{
    if (m_paintChrome == on)
        return;
    m_paintChrome = on;
    update();
}

void StoryStage::setScene(const QPixmap &bg, const QPixmap &cg,
                          const QVector<Figure> &figures,
                          const QString &speaker, const QString &line,
                          const QString &progress)
{
    m_bg = bg;
    m_cg = cg;
    m_figures = figures;
    m_speaker = speaker;
    m_line = line;
    m_progress = progress;
    update();
}

void StoryStage::resizeEvent(QResizeEvent *)
{
    update();
}

QVector<StoryStage::Place> StoryStage::layoutFigures(const QRect &win) const
{
    QVector<Figure> figs;
    for (const Figure &f : m_figures) {
        if (!f.pixmap.isNull())
            figs.push_back(f);
    }
    const int n = figs.size();
    QVector<Place> out;
    if (n <= 0)
        return out;

    const bool dossier = (m_view == View::Dossier);
    // Mockup: on-screen height ≈ 640 × scale on a 1080p frame. KeepAspectRatio.
    const double unit = win.height() * (640.0 / 1080.0);
    double sideScale = 1.60;
    double midScale = 1.18;
    if (n <= 1) {
        sideScale = midScale = dossier ? 1.58 : 1.70;
    } else if (n == 2) {
        sideScale = midScale = dossier ? 1.59 : 1.66;
    } else if (n == 3) {
        sideScale = dossier ? 1.43 : 1.50;
        midScale = dossier ? 1.18 : 1.22;
    } else if (n == 4) {
        // Set 17 floor: sides ~1.29, center readable (~1.06), not as tiny as set 14.
        sideScale = 1.29;
        midScale = 1.06;
    } else {
        // Five people (t52u): shrink a bit more and spread out; center stays ≥ ~1.03.
        sideScale = 1.21;
        midScale = 1.03;
    }

    QVector<double> xs;
    if (dossier) {
        if (n == 1)
            xs = {0.70};
        else if (n == 2)
            xs = {0.521, 0.844};
        else if (n == 3)
            xs = {0.525, 0.715, 0.898};
        else if (n == 4)
            xs = {0.506, 0.696, 0.786, 0.910};
        else
            xs = {0.494, 0.640, 0.723, 0.804, 0.931};
    } else {
        if (n == 1)
            xs = {figs.first().slot < 0 ? 0.32 : (figs.first().slot > 0 ? 0.68 : 0.50)};
        else if (n == 2)
            xs = {0.208, 0.792};
        else if (n == 3)
            xs = {0.22, 0.50, 0.80};
        else if (n == 4)
            xs = {0.18, 0.40, 0.60, 0.84};
        else
            xs = {0.14, 0.32, 0.50, 0.68, 0.88};
    }

    // Order figures left-to-right by official slot, then map onto xs.
    std::stable_sort(figs.begin(), figs.end(), [](const Figure &a, const Figure &b) {
        return a.slot < b.slot;
    });
    const int baseY = win.bottom() + int(win.height() * 0.04);
    for (int i = 0; i < n; ++i) {
        const Figure &f = figs.at(i);
        const bool isMid = (n >= 3 && i > 0 && i < n - 1);
        const double sc = isMid ? midScale : sideScale;
        const int destH = qMax(8, int(unit * sc + 0.5));
        const int destW = qMax(8, int(double(f.pixmap.width()) / qMax(1, f.pixmap.height()) * destH + 0.5));
        const double xf = (i < xs.size()) ? xs.at(i) : (double(i + 1) / (n + 1));
        const int cx = win.left() + int(win.width() * xf);
        QRect dest(cx - destW / 2, baseY - destH, destW, destH);
        Place pl;
        pl.pixmap = f.pixmap;
        pl.dest = dest;
        pl.dim = f.speaking ? 0.0 : (isMid ? 0.18 : 0.22);
        // Back (center / inner) first, sides in front — layered toward the middle.
        pl.z = isMid ? 0 : 1;
        if (f.speaking)
            pl.z += 2;
        out.push_back(pl);
    }
    std::stable_sort(out.begin(), out.end(), [](const Place &a, const Place &b) {
        return a.z < b.z;
    });
    return out;
}

void StoryStage::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);
    p.fillRect(rect(), QColor(6, 8, 10));

    const QRect win = rect();
    if (!m_cg.isNull()) {
        drawCover(&p, m_cg, win);
    } else {
        drawCover(&p, m_bg, win);
        const QVector<Place> places = layoutFigures(win);
        for (const Place &pl : places) {
            QPixmap draw = pl.pixmap;
            if (pl.dim > 0.01 && !draw.isNull()) {
                draw = draw.copy();
                // Only darken opaque pixels — never fill the transparent canvas,
                // which would paint a dark rectangle over the background.
                QPainter tmp(&draw);
                tmp.setCompositionMode(QPainter::CompositionMode_SourceAtop);
                tmp.fillRect(draw.rect(), QColor(0, 0, 0, int(pl.dim * 255)));
                tmp.end();
            }
            p.setCompositionMode(QPainter::CompositionMode_SourceOver);
            p.drawPixmap(pl.dest, draw);
        }
    }

    // 对话模式始终绘制对白；卷宗模式文字只留在左侧交谈窗，舞台不再叠字幕。
    if (m_view != View::Dialog)
        return;


    // Bottom gradient for immersive type (no hard box).
    const int gh = qBound(220, int(height() * 0.40), 420);
    QLinearGradient g(0, height() - gh, 0, height());
    g.setColorAt(0.0, QColor(8, 10, 12, 0));
    g.setColorAt(0.35, QColor(8, 10, 12, 80));
    g.setColorAt(1.0, QColor(8, 10, 12, 210));
    p.fillRect(QRect(0, height() - gh, width(), gh), g);

    const int cx = width() / 2;
    const bool extras = m_paintChrome && m_view == View::Dialog;
    int y = height() - int(height() * (280.0 / 1080.0));
    if (!m_speaker.isEmpty()) {
        const QFont nf = Theme::uiFont(12, true);
        p.setFont(nf);
        const QFontMetrics fm(nf);
        const int nw = fm.horizontalAdvance(m_speaker) + 28;
        const QRect plate(cx - nw / 2, y, nw, 26);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0xD2, 0xFF, 0x48));
        p.drawRoundedRect(plate, 13, 13);
        p.setPen(QColor(0x11, 0x14, 0x11));
        p.drawText(plate, Qt::AlignCenter, m_speaker);
        y = plate.bottom() + 16;
    }
    if (!m_line.isEmpty()) {
        const QFont bf = Theme::uiFont(16);
        p.setFont(bf);
        p.setPen(QColor(0xF2, 0xF4, 0xF0));
        const int maxW = qBound(480, int(width() * 0.66), 1280);
        const int bottomPad = extras ? 56 : 36;
        const QRect textRect(cx - maxW / 2, y, maxW, height() - y - bottomPad);
        p.drawText(textRect, Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, m_line);
    }

    if (!extras)
        return;

    // 进度改由左下角可点控件绘制，避免与「本章结束」提示重叠。

    // 点击继续
    const int hx = cx;
    const int hy = height() - 52;
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0xD2, 0xFF, 0x48));
    QPolygon tip;
    tip << QPoint(hx - 6, hy) << QPoint(hx + 6, hy) << QPoint(hx, hy + 8);
    p.drawPolygon(tip);
    p.setFont(Theme::uiFont(8, true));
    p.setPen(QColor(0xF2, 0xF4, 0xF0));
    p.drawText(QRect(hx - 60, hy + 10, 120, 16), Qt::AlignCenter, QStringLiteral("点击继续"));
}

void StoryStage::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        emit clicked();
}

// ---------------------------------------------------------------------------
// StoryPlayer
// ---------------------------------------------------------------------------

StoryPlayer::StoryPlayer(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("storyPlayer"));
    setFocusPolicy(Qt::StrongFocus);
    setStyleSheet(QStringLiteral("QWidget#storyPlayer { background: #0a0c0e; }"));
    setAutoFillBackground(true);
    QPalette pal = palette();
    pal.setColor(QPalette::Window, QColor(0x0A, 0x0C, 0x0E));
    setPalette(pal);

    m_stage = new StoryStage(this);
    connect(m_stage, &StoryStage::clicked, this, &StoryPlayer::onStageClicked);

    m_btnBack = new QPushButton(QStringLiteral("◀  返回"), this);
    m_btnBack->setFont(Theme::uiFont(9, true));
    m_btnBack->setCursor(Qt::PointingHandCursor);
    m_btnBack->setStyleSheet(QString::fromUtf8(kChromeBtn));
    m_btnBack->setFixedHeight(32);
    connect(m_btnBack, &QPushButton::clicked, this, &StoryPlayer::goBack);

    m_titlePill = new QLabel(this);
    m_titlePill->setAlignment(Qt::AlignCenter);
    m_titlePill->setStyleSheet(QStringLiteral(
        "QLabel { background: rgba(10,12,14,200); color: #f2f4f0; border: 1px solid #2a3230;"
        " padding: 4px 16px; border-radius: 8px; }"));
    m_titlePill->setFont(Theme::uiFont(9, true));

    m_btnPrevChapter = new QPushButton(this);
    m_btnNextChapter = new QPushButton(this);
    m_btnPrevChapter->setIcon(chapterArrowIcon(true));
    m_btnNextChapter->setIcon(chapterArrowIcon(false));
    for (QPushButton *b : {m_btnPrevChapter, m_btnNextChapter}) {
        b->setCursor(Qt::PointingHandCursor);
        b->setStyleSheet(QString::fromUtf8(kChapterBtn));
        b->setFixedSize(32, 32);
        b->setIconSize(QSize(22, 22));
        b->setToolTip(b == m_btnPrevChapter ? QStringLiteral("上一个剧情片段")
                                            : QStringLiteral("下一个剧情片段"));
        b->setText(QString());
    }
    connect(m_btnPrevChapter, &QPushButton::clicked, this, [this]() { stepChapter(-1); });
    connect(m_btnNextChapter, &QPushButton::clicked, this, [this]() { stepChapter(1); });

    m_modeBox = new QWidget(this);
    m_modeBox->setStyleSheet(QStringLiteral(
        "QWidget { background: rgba(10,12,14,200); border: 1px solid #2a3230; border-radius: 8px; }"));
    auto *modeLay = new QHBoxLayout(m_modeBox);
    modeLay->setContentsMargins(3, 3, 3, 3);
    modeLay->setSpacing(0);
    m_btnDialog = new QPushButton(QStringLiteral("对话"), m_modeBox);
    m_btnDossier = new QPushButton(QStringLiteral("卷宗"), m_modeBox);
    for (QPushButton *b : {m_btnDialog, m_btnDossier}) {
        b->setFont(Theme::uiFont(9, true));
        b->setCursor(Qt::PointingHandCursor);
        b->setCheckable(true);
        b->setFixedHeight(26);
        b->setFlat(true);
    }
    m_btnDialog->setChecked(true);
    m_btnDialog->setStyleSheet(QString::fromUtf8(kModeOn));
    m_btnDossier->setStyleSheet(QString::fromUtf8(kModeOff));
    modeLay->addWidget(m_btnDialog);
    modeLay->addWidget(m_btnDossier);
    connect(m_btnDialog, &QPushButton::clicked, this, [this]() { setViewMode(0); });
    connect(m_btnDossier, &QPushButton::clicked, this, [this]() { setViewMode(1); });

    m_music = new StoryMusic(this);
    connect(m_music, &StoryMusic::statusChanged, this, &StoryPlayer::updateMusicPill);

    auto makeRailBtn = [this]() {
        auto *b = new QPushButton(this);
        b->setCursor(Qt::PointingHandCursor);
        b->setStyleSheet(QString::fromUtf8(kIconRail));
        b->setFixedSize(36, 36);
        b->setIconSize(QSize(22, 22));
        b->setText(QString());
        b->setFocusPolicy(Qt::NoFocus);
        b->setAutoDefault(false);
        b->setDefault(false);
        return b;
    };
    m_btnFullscreen = makeRailBtn();
    m_btnAuto = makeRailBtn();
    m_btnMusic = makeRailBtn();
    m_btnHideUi = makeRailBtn();
    m_btnFullscreen->setToolTip(QStringLiteral("全屏"));
    m_btnAuto->setToolTip(QStringLiteral("自动播放"));
    m_btnMusic->setToolTip(QStringLiteral("音乐"));
    m_btnHideUi->setToolTip(QStringLiteral("隐藏 UI"));
    connect(m_btnFullscreen, &QPushButton::clicked, this, [this]() {
        setWindowFullscreen(!(window() && window()->isFullScreen()));
    });
    connect(m_btnAuto, &QPushButton::clicked, this, [this]() { setAutoPlay(!m_autoPlay); });
    connect(m_btnMusic, &QPushButton::clicked, this, [this]() { toggleMusic(); });
    connect(m_btnHideUi, &QPushButton::clicked, this, [this]() { setChromeHidden(true); });

    m_btnSpeedChip = new QPushButton(QStringLiteral("1x"), this);
    m_btnSpeedChip->setFont(Theme::uiFont(8, true));
    m_btnSpeedChip->setCursor(Qt::PointingHandCursor);
    m_btnSpeedChip->setStyleSheet(QString::fromUtf8(kSpeedBtn));
    m_btnSpeedChip->setFixedSize(32, 36);
    m_btnSpeedChip->setToolTip(QStringLiteral("展开选择自动播放速度"));
    connect(m_btnSpeedChip, &QPushButton::clicked, this, [this]() { setSpeedMenuOpen(!m_speedOpen); });

    m_speedMenu = new QWidget(this);
    m_speedMenu->setStyleSheet(QStringLiteral("QWidget { background: transparent; border: none; }"));
    auto *spLay = new QHBoxLayout(m_speedMenu);
    spLay->setContentsMargins(0, 0, 0, 0);
    spLay->setSpacing(4);
    auto makeSp = [this, spLay](QPushButton *&slot, const QString &lab, int mul) {
        slot = new QPushButton(lab, m_speedMenu);
        slot->setFont(Theme::uiFont(8, true));
        slot->setCursor(Qt::PointingHandCursor);
        slot->setFixedSize(32, 36);
        slot->setStyleSheet(QString::fromUtf8(kSpeedBtn));
        slot->setFocusPolicy(Qt::NoFocus);
        connect(slot, &QPushButton::clicked, this, [this, mul]() {
            setAutoSpeed(mul);
            setSpeedMenuOpen(false);
        });
        spLay->addWidget(slot);
    };
    makeSp(m_btnSpeed1, QStringLiteral("1x"), 1);
    makeSp(m_btnSpeed2, QStringLiteral("2x"), 2);
    makeSp(m_btnSpeed4, QStringLiteral("4x"), 4);
    makeSp(m_btnSpeed8, QStringLiteral("8x"), 8);
    m_speedMenu->setFixedSize(32 * 4 + 4 * 3, 36);
    m_speedMenu->hide();

    m_btnReveal = new QPushButton(this);
    m_btnReveal->setCursor(Qt::PointingHandCursor);
    m_btnReveal->setStyleSheet(QString::fromUtf8(kIconReveal));
    m_btnReveal->setFixedSize(36, 36);
    m_btnReveal->setIconSize(QSize(22, 22));
    m_btnReveal->setText(QString());
    m_btnReveal->setFocusPolicy(Qt::NoFocus);
    m_btnReveal->setToolTip(QStringLiteral("显示 UI"));
    m_btnReveal->hide();
    connect(m_btnReveal, &QPushButton::clicked, this, [this]() { setChromeHidden(false); });

    m_btnProgress = new QPushButton(this);
    m_btnProgress->setFont(Theme::uiFont(8));
    m_btnProgress->setCursor(Qt::ArrowCursor);
    m_btnProgress->setFocusPolicy(Qt::NoFocus);
    m_btnProgress->setStyleSheet(QString::fromUtf8(kProgressIdle));
    m_btnProgress->setFixedHeight(28);
    connect(m_btnProgress, &QPushButton::clicked, this, &StoryPlayer::onProgressClicked);

    m_chapterIndexPanel = new QFrame(this);
    m_chapterIndexPanel->setObjectName(QStringLiteral("chapterIndexPanel"));
    m_chapterIndexPanel->setStyleSheet(QString::fromUtf8(kIndexPanel));
    m_chapterIndexPanel->hide();
    auto *idxLay = new QVBoxLayout(m_chapterIndexPanel);
    idxLay->setContentsMargins(12, 10, 12, 10);
    idxLay->setSpacing(6);
    auto *idxTop = new QWidget(m_chapterIndexPanel);
    auto *idxTopLay = new QHBoxLayout(idxTop);
    idxTopLay->setContentsMargins(0, 0, 0, 0);
    idxTopLay->setSpacing(8);
    m_indexHead = new QLabel(QStringLiteral("章节索引"), idxTop);
    m_indexHead->setFont(Theme::uiFont(11, true));
    m_indexHead->setStyleSheet(QStringLiteral("color: #d2ff48; background: transparent; border: none;"));
    m_btnIndexClose = new QPushButton(QStringLiteral("关闭"), idxTop);
    m_btnIndexClose->setFont(Theme::uiFont(8, true));
    m_btnIndexClose->setCursor(Qt::PointingHandCursor);
    m_btnIndexClose->setFocusPolicy(Qt::NoFocus);
    m_btnIndexClose->setFixedSize(52, 24);
    m_btnIndexClose->setStyleSheet(QString::fromUtf8(kIndexRow));
    connect(m_btnIndexClose, &QPushButton::clicked, this, [this]() { setChapterIndexOpen(false); });
    idxTopLay->addWidget(m_indexHead, 1);
    idxTopLay->addWidget(m_btnIndexClose, 0);
    m_indexHint = new QLabel(m_chapterIndexPanel);
    m_indexHint->setFont(Theme::uiFont(8));
    m_indexHint->setWordWrap(true);
    m_indexHint->setStyleSheet(QStringLiteral("color: #969e98; background: transparent; border: none;"));
    m_indexNextWrap = new QWidget(m_chapterIndexPanel);
    auto *nextLay = new QVBoxLayout(m_indexNextWrap);
    nextLay->setContentsMargins(0, 2, 0, 4);
    nextLay->setSpacing(0);
    m_btnIndexNext = new QPushButton(m_indexNextWrap);
    m_btnIndexNext->setFont(Theme::uiFont(10, true));
    m_btnIndexNext->setCursor(Qt::PointingHandCursor);
    m_btnIndexNext->setFocusPolicy(Qt::NoFocus);
    m_btnIndexNext->setMinimumHeight(44);
    m_btnIndexNext->setStyleSheet(QString::fromUtf8(kIndexNextHero));
    nextLay->addWidget(m_btnIndexNext);
    m_indexArea = new QScrollArea(m_chapterIndexPanel);
    m_indexArea->setWidgetResizable(true);
    m_indexArea->setFrameShape(QFrame::NoFrame);
    m_indexArea->setStyleSheet(QStringLiteral(
        "QScrollArea { background: transparent; border: none; }"
        "QScrollBar:vertical { width: 10px; background: #1a1e1c; border-radius: 5px; }"
        "QScrollBar::handle:vertical { background: #7a827c; border-radius: 5px; min-height: 28px; }"
        "QScrollBar::handle:vertical:hover { background: #d2ff48; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }"));
    m_indexList = new QWidget;
    m_indexArea->setWidget(m_indexList);
    idxLay->addWidget(idxTop);
    idxLay->addWidget(m_indexHint);
    idxLay->addWidget(m_indexNextWrap);
    idxLay->addWidget(m_indexArea, 1);

    m_transcriptScrollTimer = new QTimer(this);
    m_transcriptScrollTimer->setInterval(16);
    connect(m_transcriptScrollTimer, &QTimer::timeout, this, &StoryPlayer::tickTranscriptScroll);

    m_autoTimer = new QTimer(this);
    m_autoTimer->setSingleShot(true);
    connect(m_autoTimer, &QTimer::timeout, this, [this]() {
        if (!m_autoPlay)
            return;
        if (m_beatIndex < m_beats.size() - 1) {
            showBeat(m_beatIndex + 1);
            scheduleAutoPlay();
        }
    });

    m_dossierPanel = new QFrame(this);
    m_dossierPanel->setStyleSheet(QStringLiteral(
        "QFrame { background: rgba(10,12,14,214); border: 1px solid #2a3230; border-radius: 8px; }"));
    auto *dLay = new QVBoxLayout(m_dossierPanel);
    dLay->setContentsMargins(22, 18, 16, 16);
    dLay->setSpacing(4);
    m_dossierSegLab = new QLabel(QStringLiteral("本段交谈"), m_dossierPanel);
    m_dossierSegLab->setFont(Theme::uiFont(8, true));
    m_dossierSegLab->setStyleSheet(QStringLiteral("color: #d2ff48; background: transparent; border: none;"));
    m_dossierHead = new QLabel(m_dossierPanel);
    m_dossierHead->setFont(Theme::uiFont(12, true));
    m_dossierHead->setStyleSheet(QStringLiteral("color: #f2f4f0; background: transparent; border: none;"));
    m_dossierHead->setWordWrap(true);
    m_dossierKicker = new QLabel(m_dossierPanel);
    m_dossierKicker->setFont(Theme::uiFont(8));
    m_dossierKicker->setStyleSheet(QStringLiteral("color: #969e98; background: transparent; border: none;"));
    m_dossierRule = new QFrame(m_dossierPanel);
    m_dossierRule->setFrameShape(QFrame::HLine);
    m_dossierRule->setStyleSheet(QStringLiteral("color: #464e4a; background: #464e4a; max-height: 1px;"));
    m_transcriptArea = new QScrollArea(m_dossierPanel);
    m_transcriptArea->setWidgetResizable(true);
    m_transcriptArea->setFrameShape(QFrame::NoFrame);
    m_transcriptArea->setStyleSheet(QStringLiteral(
        "QScrollArea { background: transparent; border: none; }"
        "QScrollBar:vertical { width: 12px; background: #1a1e1c; margin: 0; border-radius: 6px; }"
        "QScrollBar::handle:vertical { background: #7a827c; border-radius: 6px; min-height: 36px; }"
        "QScrollBar::handle:vertical:hover { background: #d2ff48; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; width: 0; }"
        "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: #1a1e1c; }"));
    m_transcriptArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    m_transcript = new TranscriptView;
    m_transcript->onJump = [this](int beat) {
        stopTranscriptScrollAnim();
        showBeat(beat);
        scrollTranscriptToCurrent(true);
    };
    m_transcriptArea->setWidget(m_transcript);
    if (QScrollBar *bar = m_transcriptArea->verticalScrollBar()) {
        connect(bar, &QScrollBar::sliderPressed, this, [this]() {
            m_userDraggingScroll = true;
            stopTranscriptScrollAnim();
        });
        connect(bar, &QScrollBar::sliderMoved, this, &StoryPlayer::onTranscriptSliderMoved);
        connect(bar, &QScrollBar::valueChanged, this, [this](int value) {
            if (m_userDraggingScroll && !m_settingScroll)
                onTranscriptSliderMoved(value);
        });
        connect(bar, &QScrollBar::sliderReleased, this, [this]() {
            if (m_transcriptArea)
                onTranscriptSliderMoved(m_transcriptArea->verticalScrollBar()->value());
            // Leave the list where the user dragged it; do not snap back to the 1/3 anchor.
            m_userDraggingScroll = false;
        });
    }
    m_dossierProgress = new QPushButton(m_dossierPanel);
    m_dossierProgress->setFont(Theme::uiFont(8));
    m_dossierProgress->setFlat(true);
    m_dossierProgress->setFocusPolicy(Qt::NoFocus);
    m_dossierProgress->setCursor(Qt::ArrowCursor);
    m_dossierProgress->setStyleSheet(QString::fromUtf8(kProgressIdle));
    m_dossierProgress->setMinimumHeight(26);
    connect(m_dossierProgress, &QPushButton::clicked, this, &StoryPlayer::onProgressClicked);
    dLay->addWidget(m_dossierSegLab);
    dLay->addWidget(m_dossierHead);
    dLay->addWidget(m_dossierKicker);
    dLay->addWidget(m_dossierRule);
    dLay->addWidget(m_transcriptArea, 1);
    dLay->addWidget(m_dossierProgress);
    m_dossierPanel->hide();

    const bool openDossier = QCoreApplication::arguments().contains(QStringLiteral("--open-dossier"));
    setViewMode(openDossier ? 1 : 0);
    if (QCoreApplication::arguments().contains(QStringLiteral("--hide-ui")))
        setChromeHidden(true);
    updateRailButtons();
}

void StoryPlayer::layoutChrome()
{
    const int w = width();
    const int h = height();
    if (m_stage)
        m_stage->setGeometry(0, 0, w, h);

    const bool show = isVisible() && !m_chromeHidden;
    const int top = int(h * (22.0 / 1080.0));

    m_btnBack->adjustSize();
    m_btnBack->setGeometry(24, top, qMax(88, m_btnBack->sizeHint().width() + 8), 32);
    m_btnBack->setVisible(show);

    m_modeBox->adjustSize();
    const int mw = qMax(168, m_modeBox->sizeHint().width());
    m_modeBox->setGeometry(w - 24 - mw, top, mw, 32);
    m_modeBox->setVisible(show);

    m_titlePill->adjustSize();
    const int tw = qBound(160, m_titlePill->sizeHint().width() + 8, w - 420);
    const int arrow = 32;
    const int gap = 4;
    const int total = arrow + gap + tw + gap + arrow;
    const int x0 = qMax(24 + m_btnBack->width() + 8, (w - total) / 2);
    m_btnPrevChapter->setGeometry(x0, top, arrow, 32);
    m_titlePill->setGeometry(x0 + arrow + gap, top, tw, 32);
    m_btnNextChapter->setGeometry(x0 + arrow + gap + tw + gap, top, arrow, 32);
    m_titlePill->setVisible(show);
    m_btnPrevChapter->setVisible(show);
    m_btnNextChapter->setVisible(show);
    updateChapterButtons();

    // 交谈框伸到原左上角音乐键的位置（标题行之下），不再留空被挡住。
    const int px = int(24.0 * w / 1920.0);
    const int py = top + 32 + 8;
    const int pw = qBound(280, int(676.0 * w / 1920.0), int(w * 0.42));
    const int ph = h - py - int(24.0 * h / 1080.0);
    m_dossierPanel->setGeometry(px, py, pw, qMax(200, ph));
    // 卷宗隐藏 UI 时左侧交谈窗仍保留，只收掉标题/进度/滑块与顶栏右轨。
    m_dossierPanel->setVisible(isVisible() && m_viewMode == 1);
    updateDossierReadingChrome();

    const int btnW = 36;
    const int btnH = 36;
    const int railGap = 6;
    const int right = w - 16;
    const int bottom = h - 16;
    const int xRail = right - btnW;
    const int yHide = bottom - btnH;
    const int yMusic = yHide - railGap - btnH;
    const int yAuto = yMusic - railGap - btnH;
    const int yFull = yAuto - railGap - btnH;
    m_btnFullscreen->setGeometry(xRail, yFull, btnW, btnH);
    m_btnAuto->setGeometry(xRail, yAuto, btnW, btnH);
    m_btnMusic->setGeometry(xRail, yMusic, btnW, btnH);
    m_btnHideUi->setGeometry(xRail, yHide, btnW, btnH);
    m_btnFullscreen->setVisible(show);
    m_btnAuto->setVisible(show);
    m_btnMusic->setVisible(show);
    m_btnHideUi->setVisible(show);

    m_btnSpeedChip->setText(QStringLiteral("%1x").arg(m_autoMul));
    m_btnSpeedChip->setGeometry(xRail - 4 - 32, yAuto, 32, btnH);
    m_btnSpeedChip->setVisible(show && !m_speedOpen);
    if (m_speedMenu) {
        const int smW = m_speedMenu->width();
        m_speedMenu->setGeometry(xRail - 4 - smW, yAuto, smW, btnH);
        m_speedMenu->setVisible(show && m_speedOpen);
    }

    updateProgressChip();
    if (m_btnProgress) {
        m_btnProgress->adjustSize();
        const int pwChip = qBound(160, m_btnProgress->sizeHint().width() + 16, 320);
        m_btnProgress->setGeometry(20, h - 44, pwChip, 28);
        m_btnProgress->setVisible(show && m_viewMode == 0);
    }
    if (m_chapterIndexPanel) {
        const bool showIdx = show && m_indexOpen && atChapterEnd();
        const int iw = (m_viewMode == 1) ? qBound(300, pw, 460) : 440;
        const int ih = qBound(240, int(h * 0.56), 640);
        const int ix = (m_viewMode == 1) ? px : 20;
        const int iy = (m_viewMode == 1)
                           ? qMax(py, py + qMax(200, ph) - 8 - ih)
                           : (h - 44 - 8 - ih);
        m_chapterIndexPanel->setGeometry(ix, qMax(top + 40, iy), iw, ih);
        m_chapterIndexPanel->setVisible(showIdx);
    }

    m_btnReveal->setGeometry(xRail, yHide, btnW, btnH);
    m_btnReveal->setVisible(isVisible() && m_chromeHidden);

    if (m_stage)
        m_stage->setPaintChrome(!m_chromeHidden);

    if (show) {
        m_btnBack->raise();
        m_titlePill->raise();
        m_btnPrevChapter->raise();
        m_btnNextChapter->raise();
        m_modeBox->raise();
        m_btnFullscreen->raise();
        m_btnAuto->raise();
        m_btnMusic->raise();
        m_btnHideUi->raise();
        if (m_btnSpeedChip->isVisible())
            m_btnSpeedChip->raise();
        if (m_speedMenu && m_speedMenu->isVisible())
            m_speedMenu->raise();
        if (m_btnProgress && m_btnProgress->isVisible())
            m_btnProgress->raise();
        if (m_chapterIndexPanel && m_chapterIndexPanel->isVisible())
            m_chapterIndexPanel->raise();
    }
    if (m_dossierPanel && m_dossierPanel->isVisible())
        m_dossierPanel->raise();
    if (m_btnReveal->isVisible())
        m_btnReveal->raise();
}

void StoryPlayer::updateDossierReadingChrome()
{
    const bool reading = (m_viewMode == 1 && m_chromeHidden);
    if (m_dossierSegLab)
        m_dossierSegLab->setVisible(!reading);
    if (m_dossierHead)
        m_dossierHead->setVisible(!reading);
    if (m_dossierKicker)
        m_dossierKicker->setVisible(!reading);
    if (m_dossierRule)
        m_dossierRule->setVisible(!reading);
    if (m_dossierProgress)
        m_dossierProgress->setVisible(!reading);
    if (m_dossierPanel) {
        if (QLayout *lay = m_dossierPanel->layout())
            lay->setContentsMargins(22, 18, reading ? 28 : 16, 16);
    }
    if (m_transcriptArea) {
        m_transcriptArea->setVerticalScrollBarPolicy(
            reading ? Qt::ScrollBarAlwaysOff : Qt::ScrollBarAlwaysOn);
        if (QScrollBar *bar = m_transcriptArea->verticalScrollBar())
            bar->setVisible(!reading);
    }
}

void StoryPlayer::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    layoutChrome();
}

void StoryPlayer::hideEvent(QHideEvent *event)
{
    if (m_autoTimer)
        m_autoTimer->stop();
    stopTranscriptScrollAnim();
    m_indexOpen = false;
    if (m_music)
        m_music->stop();
    QWidget::hideEvent(event);
}

void StoryPlayer::updateMusicPill()
{
    updateRailButtons();
}

void StoryPlayer::updateRailButtons()
{
    const bool fs = window() && window()->isFullScreen();
    if (m_btnFullscreen) {
        styleIconButton(m_btnFullscreen, fs ? RailGlyph::FullscreenExit : RailGlyph::FullscreenExpand, fs);
        m_btnFullscreen->setToolTip(fs ? QStringLiteral("退出全屏") : QStringLiteral("全屏"));
    }
    if (m_btnAuto) {
        styleIconButton(m_btnAuto, RailGlyph::AutoLoop, m_autoPlay);
        m_btnAuto->setToolTip(m_autoPlay ? QStringLiteral("自动播放（开）")
                                         : QStringLiteral("自动播放"));
    }
    if (m_btnMusic) {
        styleIconButton(m_btnMusic, m_musicOn ? RailGlyph::MusicNote : RailGlyph::MusicMute, m_musicOn);
        if (m_music)
            m_btnMusic->setToolTip(m_music->pillTip());
        else
            m_btnMusic->setToolTip(m_musicOn ? QStringLiteral("音乐")
                                             : QStringLiteral("已静音，点击恢复"));
    }
    if (m_btnHideUi) {
        styleIconButton(m_btnHideUi, RailGlyph::UiWindow, false);
        m_btnHideUi->setToolTip(QStringLiteral("隐藏 UI"));
    }
    if (m_btnReveal) {
        styleIconButton(m_btnReveal, RailGlyph::UiWindow, false, true);
        m_btnReveal->setToolTip(QStringLiteral("显示 UI"));
    }
    if (m_btnSpeedChip)
        m_btnSpeedChip->setText(QStringLiteral("%1x").arg(m_autoMul));
    const auto paintSp = [this](QPushButton *b, int mul) {
        if (b)
            b->setStyleSheet(QString::fromUtf8(m_autoMul == mul ? kSpeedOn : kSpeedBtn));
    };
    paintSp(m_btnSpeed1, 1);
    paintSp(m_btnSpeed2, 2);
    paintSp(m_btnSpeed4, 4);
    paintSp(m_btnSpeed8, 8);
}

void StoryPlayer::updateChapterButtons()
{
    if (!m_btnPrevChapter || !m_btnNextChapter)
        return;
    const bool hasPrev = m_chapterIndex > 0;
    const bool hasNext = m_chapterIndex + 1 < m_pack.chapters.size();
    m_btnPrevChapter->setEnabled(hasPrev);
    m_btnNextChapter->setEnabled(hasNext);
}

void StoryPlayer::toggleMusic()
{
    m_musicOn = !m_musicOn;
    if (m_music)
        m_music->setEnabled(m_musicOn);
    updateRailButtons();
}

void StoryPlayer::setChromeHidden(bool hidden)
{
    if (m_chromeHidden == hidden)
        return;
    m_chromeHidden = hidden;
    if (hidden) {
        setSpeedMenuOpen(false);
        m_indexOpen = false;
        if (m_chapterIndexPanel)
            m_chapterIndexPanel->hide();
    }
    layoutChrome();
}

void StoryPlayer::setSpeedMenuOpen(bool open)
{
    m_speedOpen = open;
    layoutChrome();
    updateRailButtons();
}

void StoryPlayer::setAutoPlay(bool on)
{
    m_autoPlay = on;
    if (m_autoPlay) {
        scheduleAutoPlay();
        if (m_viewMode == 1)
            scrollTranscriptToCurrent(false);
    } else {
        if (m_autoTimer)
            m_autoTimer->stop();
        stopTranscriptScrollAnim();
        if (m_viewMode == 1)
            scrollTranscriptToCurrent(true);
    }
    updateRailButtons();
}

void StoryPlayer::setAutoSpeed(int mul)
{
    if (mul != 1 && mul != 2 && mul != 4 && mul != 8)
        mul = 1;
    m_autoMul = mul;
    updateRailButtons();
    if (m_autoPlay)
        scheduleAutoPlay();
    layoutChrome();
}

void StoryPlayer::scheduleAutoPlay()
{
    if (!m_autoTimer)
        return;
    if (!m_autoPlay || m_beatIndex >= m_beats.size() - 1) {
        m_autoTimer->stop();
        return;
    }
    m_autoTimer->start(autoIntervalMs());
}

int StoryPlayer::autoIntervalMs() const
{
    // 间隔 = 基准时间 / 倍率。2x 为 1x 的两倍快（等待减半），依此类推。
    // 1x 基准 3000ms，按字数最多再加 900ms，读一句普通对白较从容。
    int extra = 0;
    if (m_beatIndex >= 0 && m_beatIndex < m_beats.size())
        extra = qBound(0, m_beats.at(m_beatIndex).text.size() * 28, 900);
    const int unit = 3000 + extra;
    return qMax(350, unit / qMax(1, m_autoMul));
}

void StoryPlayer::setWindowFullscreen(bool on)
{
    QWidget *win = window();
    if (!win)
        return;
    if (on)
        win->showFullScreen();
    else if (win->isFullScreen())
        win->showNormal();
    QCoreApplication::processEvents();
    updateRailButtons();
    layoutChrome();
}

void StoryPlayer::stepChapter(int delta)
{
    if (delta == 0)
        return;
    const int next = m_chapterIndex + delta;
    if (next < 0 || next >= m_pack.chapters.size())
        return;
    loadChapter(next);
}

void StoryPlayer::setDataStore(DataStore *store)
{
    m_store = store;
    if (m_music && store) {
        m_music->setDataDir(store->dataDirectory());
        m_music->setOverlayDir(store->storyOverlayDir());
    }
}

void StoryPlayer::setGalleryHook(const std::function<void(const QString &)> &hook)
{
    m_galleryHook = hook;
}

void StoryPlayer::setViewMode(int mode)
{
    m_viewMode = (mode == 1) ? 1 : 0;
    if (m_btnDialog) {
        m_btnDialog->setChecked(m_viewMode == 0);
        m_btnDialog->setStyleSheet(QString::fromUtf8(m_viewMode == 0 ? kModeOn : kModeOff));
    }
    if (m_btnDossier) {
        m_btnDossier->setChecked(m_viewMode == 1);
        m_btnDossier->setStyleSheet(QString::fromUtf8(m_viewMode == 1 ? kModeOn : kModeOff));
    }
    if (m_stage)
        m_stage->setView(m_viewMode == 1 ? StoryStage::View::Dossier : StoryStage::View::Dialog);
    layoutChrome();
    if (m_viewMode == 1)
        refreshTranscript();
}

void StoryPlayer::openEvent(const QString &timelineId)
{
    if (!m_store)
        return;
    m_pack = m_store->loadEventStory(timelineId);
    m_cache.clear();
    m_cacheOrder.clear();
    if (m_music)
        m_music->stop();
    m_beats.clear();
    m_chapterIndex = -1;
    m_beatIndex = -1;
    rebuildChapterList();
    show();
    raise();
    setFocus();
    layoutChrome();
}

void StoryPlayer::goBack()
{
    if (window() && window()->isFullScreen())
        setWindowFullscreen(false);
    setAutoPlay(false);
    setChromeHidden(false);
    hide();
    emit exitRequested();
}

void StoryPlayer::rebuildChapterList()
{
    if (m_pack.nameZh.isEmpty()) {
        m_titlePill->setText(QStringLiteral("未找到该活动的剧情"));
        if (m_stage)
            m_stage->setScene({}, {}, {}, {}, QStringLiteral("没有可播放的章节。"), {});
        return;
    }
    if (m_pack.chapters.isEmpty())
        return;
    loadChapter(0);
}

void StoryPlayer::loadChapter(int index)
{
    m_indexOpen = false;
    if (m_chapterIndexPanel)
        m_chapterIndexPanel->hide();
    stopTranscriptScrollAnim();
    m_chapterIndex = index;
    m_beats.clear();
    m_beatIndex = -1;
    if (index < 0 || index >= m_pack.chapters.size() || !m_store) {
        if (m_stage)
            m_stage->setScene({}, {}, {}, {}, QStringLiteral("没有可播放的章节。"), {});
        return;
    }
    const EventChapter &c = m_pack.chapters.at(index);
    QString path;
    if (!c.avgFileRel.isEmpty())
        path = m_store->storyAbsPath(c.avgFileRel);
    if (path.isEmpty() || !QFile::exists(path)) {
        path = m_store->storyAbsPath(QStringLiteral("events/") + m_pack.reviewId + QLatin1Char('/') + c.fileRel);
    }
    QString text;
    QFile f(path);
    if (f.open(QIODevice::ReadOnly))
        text = QString::fromUtf8(f.readAll());
    m_beats = compileScript(text);
    if (m_beats.isEmpty()) {
        Beat b;
        b.text = text.isEmpty() ? QStringLiteral("该章节没有可播放的内容。") : text.left(800);
        m_beats.push_back(b);
    }
    if (m_music) {
        QStringList keys;
        for (const Beat &b : m_beats) {
            if (!b.musicKey.isEmpty() && !keys.contains(b.musicKey))
                keys.append(b.musicKey);
        }
        m_music->ingestAssStory(c.storyTxt, keys);
    }
    showBeat(0);
}

QString StoryPlayer::chapterTitleText() const
{
    if (m_pack.nameZh.isEmpty())
        return {};
    return m_pack.nameZh;
}

QString StoryPlayer::chapterCodeText() const
{
    if (m_chapterIndex < 0 || m_chapterIndex >= m_pack.chapters.size())
        return {};
    const EventChapter &c = m_pack.chapters.at(m_chapterIndex);
    QString s = c.storyCode;
    if (!c.storyName.isEmpty()) {
        if (!s.isEmpty())
            s += QStringLiteral("  ");
        s += c.storyName;
    }
    return s;
}

QString StoryPlayer::chapterSegmentName() const
{
    if (m_chapterIndex < 0 || m_chapterIndex >= m_pack.chapters.size())
        return chapterTitleText();
    const EventChapter &c = m_pack.chapters.at(m_chapterIndex);
    if (!c.storyName.isEmpty())
        return c.storyName;
    return chapterTitleText();
}

QString StoryPlayer::chapterKicker() const
{
    if (m_chapterIndex < 0 || m_chapterIndex >= m_pack.chapters.size())
        return {};
    const EventChapter &c = m_pack.chapters.at(m_chapterIndex);
    QString s = c.avgTag;
    if (!m_beats.isEmpty() && m_beatIndex >= 0)
        s += (s.isEmpty() ? QString() : QStringLiteral("  ·  "))
            + QStringLiteral("%1 / %2").arg(m_beatIndex + 1).arg(m_beats.size());
    return s;
}

void StoryPlayer::refreshTranscript()
{
    if (!m_transcript)
        return;
    QScrollBar *bar = m_transcriptArea ? m_transcriptArea->verticalScrollBar() : nullptr;
    const int keep = bar ? bar->value() : 0;

    if (m_userDraggingScroll) {
        // Relayout/setLines resets QScrollArea to the top; only move the highlight while dragging.
        m_transcript->setCurrentBeat(m_beatIndex);
    } else {
        QVector<TranscriptView::Line> lines;
        lines.reserve(m_beats.size());
        for (int i = 0; i < m_beats.size(); ++i) {
            const Beat &b = m_beats.at(i);
            if (b.speaker.isEmpty() && b.text.isEmpty())
                continue;
            TranscriptView::Line ln;
            ln.speaker = b.speaker;
            ln.text = b.text;
            ln.beat = i;
            lines.push_back(ln);
        }
        m_transcript->setLines(lines, m_beatIndex);
    }
    if (m_dossierHead)
        m_dossierHead->setText(chapterTitleText() + (chapterCodeText().isEmpty()
                                                         ? QString()
                                                         : (QStringLiteral("  ·  ") + chapterCodeText())));
    if (m_dossierKicker)
        m_dossierKicker->setText(chapterKicker());
    updateProgressChip();
    if (!m_transcriptArea)
        return;
    if (m_userDraggingScroll) {
        m_settingScroll = true;
        if (bar)
            bar->setValue(keep);
        m_settingScroll = false;
    } else {
        const bool instant = !m_autoPlay;
        scrollTranscriptToCurrent(instant);
        if (instant) {
            QTimer::singleShot(0, this, [this]() {
                if (!m_autoPlay && !m_userDraggingScroll)
                    scrollTranscriptToCurrent(true);
            });
        }
    }
}

QString StoryPlayer::cleanDialogue(const QString &raw)
{
    QString s = raw;
    s.replace(QStringLiteral("\\n"), QStringLiteral("\n"));
    s.replace(QRegularExpression(QStringLiteral(R"(<[@/$][^>]+>)")), QString());
    s.replace(QStringLiteral("</>"), QString());
    return s.trimmed();
}

QString StoryPlayer::charStem(const QString &scriptId)
{
    QString id = scriptId.trimmed().toLower();
    const int hash = id.indexOf(QLatin1Char('#'));
    if (hash > 0)
        id = id.left(hash);
    const int dol = id.indexOf(QLatin1Char('$'));
    if (dol > 0)
        id = id.left(dol);
    return id;
}

QString StoryPlayer::resolveChar(const QString &scriptId) const
{
    if (!m_store || scriptId.isEmpty())
        return {};
    const QString low = scriptId.toLower();
    if (low == QLatin1String("left") || low == QLatin1String("right") || low == QLatin1String("middle")
        || low == QLatin1String("mid") || low == QLatin1String("char_empty") || low == QLatin1String("empty")
        || low == QLatin1String("none") || low == QLatin1String("null"))
        return {};
    return m_store->storyAssetRel(scriptId);
}

QVector<StoryPlayer::Beat> StoryPlayer::compileScript(const QString &text) const
{
    QVector<Beat> beats;
    Visual vis;
    QString pendingName;
    bool musPlay = false;
    QString musKey;
    QString musIntro;
    qreal musVol = 0.4;
    auto push = [&](const QString &speaker, const QString &line) {
        if (line.isEmpty() && speaker.isEmpty())
            return;
        Beat b;
        b.vis = vis;
        b.speaker = speaker;
        b.text = line;
        b.musicPlay = musPlay;
        b.musicKey = musKey;
        b.musicIntro = musIntro;
        b.musicVolume = musVol;
        beats.push_back(b);
    };
    auto applyChar = [&](const QHash<QString, QString> &a, bool clearIfEmpty) {
        const QString n1 = a.value(QStringLiteral("name"));
        const QString n2 = a.value(QStringLiteral("name2"));
        const QString n3 = a.value(QStringLiteral("name3"));
        if (n1.isEmpty() && n2.isEmpty() && n3.isEmpty()) {
            if (clearIfEmpty) {
                vis.left = Slot();
                vis.mid = Slot();
                vis.right = Slot();
                vis.focus = 0;
            }
            return;
        }
        if (!n2.isEmpty() || !n3.isEmpty()) {
            vis.left.scriptId = n1;
            vis.left.fileRel = resolveChar(n1);
            vis.left.on = !vis.left.fileRel.isEmpty();
            vis.right.scriptId = n2;
            vis.right.fileRel = resolveChar(n2);
            vis.right.on = !vis.right.fileRel.isEmpty();
            vis.mid = Slot();
        } else {
            vis.mid.scriptId = n1;
            vis.mid.fileRel = resolveChar(n1);
            vis.mid.on = !vis.mid.fileRel.isEmpty();
            vis.left = Slot();
            vis.right = Slot();
        }
        const QString fo = a.value(QStringLiteral("focus"));
        if (fo == QLatin1String("1") || fo == QLatin1String("l") || fo == QLatin1String("left"))
            vis.focus = 1;
        else if (fo == QLatin1String("2") || fo == QLatin1String("r") || fo == QLatin1String("right"))
            vis.focus = 3;
        else if (fo == QLatin1String("m") || fo == QLatin1String("middle") || fo == QLatin1String("mid"))
            vis.focus = 2;
        else if (fo == QLatin1String("-1") || fo == QLatin1String("all"))
            vis.focus = -1;
        else
            vis.focus = vis.mid.on ? 2 : (vis.left.on ? 1 : 0);
    };
    auto applySlot = [&](const QHash<QString, QString> &a, bool clearAll) {
        if (clearAll && a.isEmpty()) {
            vis.left = Slot();
            vis.mid = Slot();
            vis.right = Slot();
            vis.focus = 0;
            return;
        }
        const QString slot = a.value(QStringLiteral("slot")).toLower();
        Slot *target = &vis.mid;
        if (slot.startsWith(QLatin1Char('l')) && !slot.startsWith(QLatin1String("m")))
            target = &vis.left;
        else if (slot.startsWith(QLatin1Char('r')))
            target = &vis.right;
        else
            target = &vis.mid;
        const QString name = a.value(QStringLiteral("name"));
        const QString ato = a.value(QStringLiteral("ato"));
        if (name.isEmpty() && (ato == QLatin1String("0") || a.contains(QStringLiteral("afrom")))) {
            *target = Slot();
            return;
        }
        if (name.isEmpty() && a.size() <= 1) {
            *target = Slot();
            return;
        }
        if (!name.isEmpty()) {
            target->scriptId = name;
            target->fileRel = resolveChar(name);
            target->on = !target->fileRel.isEmpty();
            if (ato == QLatin1String("0"))
                target->on = false;
            // One person occupies at most one slot; drop stale copies.
            const QString stem = charStem(name);
            auto clearSame = [&](Slot &s) {
                if (&s == target || !s.on)
                    return;
                if (charStem(s.scriptId) == stem)
                    s = Slot();
            };
            clearSame(vis.left);
            clearSame(vis.mid);
            clearSame(vis.right);
        }
        const QString fo = a.value(QStringLiteral("focus")).toLower();
        if (fo == QLatin1String("l") || fo == QLatin1String("left") || fo == QLatin1String("1"))
            vis.focus = 1;
        else if (fo == QLatin1String("r") || fo == QLatin1String("right") || fo == QLatin1String("2")
                 || fo == QLatin1String("3"))
            vis.focus = 3;
        else if (fo == QLatin1String("m") || fo == QLatin1String("middle") || fo == QLatin1String("mid"))
            vis.focus = 2;
        else if (!fo.isEmpty() && fo != QLatin1String("none") && fo != QLatin1String("n"))
            vis.focus = (target == &vis.left) ? 1 : (target == &vis.right ? 3 : 2);
    };

    const QStringList lines = text.split(QLatin1Char('\n'));
    for (QString raw : lines) {
        const QString stripped = raw.trimmed();
        if (stripped.isEmpty())
            continue;
        if (stripped.startsWith(QLatin1Char('['))) {
            const auto nm = nameCmdRe().match(stripped);
            if (nm.hasMatch()) {
                pendingName = nm.captured(1).replace(QStringLiteral("\\\""), QStringLiteral("\""));
                const QString tail = cleanDialogue(nm.captured(2));
                if (!tail.isEmpty()) {
                    push(pendingName, tail);
                    pendingName.clear();
                }
                continue;
            }
            const auto cm = cmdRe().match(stripped);
            if (!cm.hasMatch())
                continue;
            const QString cmd = cm.captured(1);
            const auto attr = parseAttrs(cm.captured(2));
            const QString tail = cleanDialogue(cm.captured(3));
            const QString low = cmd.toLower();
            if (low == QLatin1String("background")) {
                const QString img = attr.value(QStringLiteral("image"));
                vis.bgId = img;
                vis.bgRel = (m_store && !img.isEmpty()) ? m_store->storyAssetRel(img) : QString();
                if (img.isEmpty()) {
                    vis.bgId.clear();
                    vis.bgRel.clear();
                }
            } else if (low == QLatin1String("image")) {
                const QString img = attr.value(QStringLiteral("image"));
                vis.cgId = img;
                vis.cgRel = (m_store && !img.isEmpty()) ? m_store->storyAssetRel(img) : QString();
                if (img.isEmpty()) {
                    vis.cgId.clear();
                    vis.cgRel.clear();
                }
            } else if (low == QLatin1String("character")) {
                applyChar(attr, true);
            } else if (low == QLatin1String("charslot")) {
                applySlot(attr, attr.isEmpty());
            } else if (low == QLatin1String("name")) {
                pendingName = attr.value(QStringLiteral("name"));
                if (!tail.isEmpty()) {
                    push(pendingName, tail);
                    pendingName.clear();
                }
            } else if (low == QLatin1String("multiline")) {
                const QString who = attr.value(QStringLiteral("name"), pendingName);
                if (!tail.isEmpty())
                    push(who, tail);
            } else if (low == QLatin1String("decision")) {
                const QString opts = attr.value(QStringLiteral("options"));
                const QStringList parts = opts.split(QLatin1Char(';'), Qt::SkipEmptyParts);
                push(QStringLiteral("博士"), QStringLiteral("【选项】") + parts.join(QStringLiteral(" / ")));
            } else if (low == QLatin1String("sticker") || low == QLatin1String("subtitle")
                       || low == QLatin1String("animtext") || low == QLatin1String("narration")
                       || low == QLatin1String("center")) {
                QString tx = attr.value(QStringLiteral("text"));
                tx = cleanDialogue(tx);
                if (!tx.isEmpty())
                    push({}, tx);
                if (!tail.isEmpty())
                    push({}, tail);
            } else if (low == QLatin1String("playmusic")) {
                musPlay = true;
                if (attr.contains(QStringLiteral("key")))
                    musKey = attr.value(QStringLiteral("key"));
                musIntro = attr.value(QStringLiteral("intro"));
                if (attr.contains(QStringLiteral("volume")))
                    musVol = attr.value(QStringLiteral("volume")).toDouble();
            } else if (low == QLatin1String("stopmusic")) {
                musPlay = false;
            } else if (low == QLatin1String("musicvolume")) {
                const QString vv = attr.value(QStringLiteral("volume"), attr.value(QStringLiteral("value")));
                if (!vv.isEmpty())
                    musVol = vv.toDouble();
            } else if (low == QLatin1String("header") || low == QLatin1String("dialog")
                       || low == QLatin1String("delay") || low == QLatin1String("blocker")
                       || low == QLatin1String("playsound") || low == QLatin1String("camerashake")
                       || low == QLatin1String("imagetween") || low == QLatin1String("cameraeffect")
                       || low == QLatin1String("bgeffect") || low == QLatin1String("stopsound")
                       || low == QLatin1String("soundvolume")
                       || low == QLatin1String("camera") || low == QLatin1String("gridbg")
                       || low == QLatin1String("curtain") || low == QLatin1String("fullscreenitem")) {
            } else if (!tail.isEmpty()) {
                push(pendingName, tail);
                pendingName.clear();
            }
            continue;
        }
        const QString body = cleanDialogue(stripped);
        if (body.startsWith(QLatin1Char('#')))
            continue;
        if (!body.isEmpty()) {
            push(pendingName, body);
            pendingName.clear();
        }
    }
    return beats;
}

QPixmap StoryPlayer::loadAsset(const QString &rel)
{
    if (rel.isEmpty() || !m_store)
        return {};
    if (m_cache.contains(rel)) {
        m_cacheOrder.removeAll(rel);
        m_cacheOrder.append(rel);
        return m_cache.value(rel);
    }
    const QString path = m_store->storyAbsPath(rel);
    QPixmap pm;
    if (!path.isEmpty())
        pm.load(path);
    m_cache.insert(rel, pm);
    m_cacheOrder.append(rel);
    while (m_cacheOrder.size() > 24) {
        const QString old = m_cacheOrder.takeFirst();
        m_cache.remove(old);
    }
    return pm;
}

void StoryPlayer::prefetchAround(int index)
{
    for (int i = index + 1; i <= index + 3 && i < m_beats.size(); ++i) {
        const Visual &v = m_beats.at(i).vis;
        if (!v.bgRel.isEmpty())
            loadAsset(v.bgRel);
        if (!v.cgRel.isEmpty())
            loadAsset(v.cgRel);
        if (v.left.on)
            loadAsset(v.left.fileRel);
        if (v.mid.on)
            loadAsset(v.mid.fileRel);
        if (v.right.on)
            loadAsset(v.right.fileRel);
    }
}

void StoryPlayer::showBeat(int index)
{
    if (m_beats.isEmpty())
        return;
    m_beatIndex = qBound(0, index, m_beats.size() - 1);
    const Beat &b = m_beats.at(m_beatIndex);
    const QPixmap bg = loadAsset(b.vis.bgRel);
    const QPixmap cg = loadAsset(b.vis.cgRel);
    QVector<StoryStage::Figure> figs;
    QSet<QString> seenStem;
    QSet<QString> seenFile;
    auto add = [&](const Slot &sl, int slot, bool speaking) {
        // Only official current-beat l/m/r; never pad with segment-wide extras.
        if (!sl.on || sl.fileRel.isEmpty())
            return;
        const QString stem = charStem(sl.scriptId);
        if (!stem.isEmpty() && seenStem.contains(stem))
            return;
        if (seenFile.contains(sl.fileRel))
            return;
        const QPixmap pm = loadAsset(sl.fileRel);
        if (pm.isNull())
            return;
        if (!stem.isEmpty())
            seenStem.insert(stem);
        seenFile.insert(sl.fileRel);
        StoryStage::Figure f;
        f.pixmap = pm;
        f.slot = slot;
        f.speaking = speaking || b.vis.focus == -1;
        figs.push_back(f);
    };
    const int fo = b.vis.focus;
    add(b.vis.left, -1, fo == 1);
    add(b.vis.mid, 0, fo == 2);
    add(b.vis.right, 1, fo == 3);

    const QString progress = QStringLiteral("%1 / %2").arg(m_beatIndex + 1).arg(m_beats.size());
    if (m_stage)
        m_stage->setScene(bg, cg, figs, b.speaker, b.text, progress);
    if (m_music)
        m_music->apply(b.musicPlay, b.musicKey, b.musicIntro, b.musicVolume);
    updateMusicPill();
    if (m_autoPlay)
        scheduleAutoPlay();

    const QString title = chapterTitleText();
    const QString seg = chapterSegmentName();
    const EventChapter *ch = (m_chapterIndex >= 0 && m_chapterIndex < m_pack.chapters.size())
                                 ? &m_pack.chapters.at(m_chapterIndex)
                                 : nullptr;
    QString pill = QStringLiteral("<span style='color:#d1d1d1; font-weight:normal;'>%1</span>")
                       .arg(title.toHtmlEscaped());
    if (ch && !ch->storyCode.isEmpty())
        pill += QStringLiteral("&nbsp;&nbsp;<span style='color:#969e98; font-weight:normal;'>%1</span>")
                    .arg(ch->storyCode.toHtmlEscaped());
    if (!seg.isEmpty())
        pill += QStringLiteral("&nbsp;&nbsp;<span style='color:#d2ff48;'>%1</span>").arg(seg.toHtmlEscaped());
    m_titlePill->setText(pill);
    m_titlePill->setTextFormat(Qt::RichText);
    const int keepScroll = (m_userDraggingScroll && m_transcriptArea && m_transcriptArea->verticalScrollBar())
                               ? m_transcriptArea->verticalScrollBar()->value()
                               : -1;
    layoutChrome();
    if (m_viewMode == 1)
        refreshTranscript();
    if (keepScroll >= 0 && m_transcriptArea) {
        if (QScrollBar *bar = m_transcriptArea->verticalScrollBar()) {
            m_settingScroll = true;
            bar->setValue(keepScroll);
            m_settingScroll = false;
        }
    }
    prefetchAround(m_beatIndex);
}

void StoryPlayer::stepForward()
{
    if (m_beatIndex < m_beats.size() - 1)
        showBeat(m_beatIndex + 1);
}

void StoryPlayer::onStageClicked()
{
    // 主动点画面：翻到下一句并取消自动播放（点到按钮不会走到这里）。
    if (m_indexOpen) {
        setChapterIndexOpen(false);
        return;
    }
    setAutoPlay(false);
    stepForward();
}

void StoryPlayer::stepBack()
{
    if (m_beatIndex > 0)
        showBeat(m_beatIndex - 1);
}

bool StoryPlayer::jumpToChapter(const QString &storyName, const QString &avgTag)
{
    for (int i = 0; i < m_pack.chapters.size(); ++i) {
        const EventChapter &c = m_pack.chapters.at(i);
        if (c.storyName != storyName)
            continue;
        if (!avgTag.isEmpty() && c.avgTag != avgTag)
            continue;
        loadChapter(i);
        return true;
    }
    return false;
}

bool StoryPlayer::jumpToLineContains(const QString &snippet)
{
    if (snippet.isEmpty())
        return false;
    for (int i = 0; i < m_beats.size(); ++i) {
        if (m_beats.at(i).text.contains(snippet)) {
            showBeat(i);
            return true;
        }
    }
    return false;
}

void StoryPlayer::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        if (m_indexOpen) {
            setChapterIndexOpen(false);
            return;
        }
        if (window() && window()->isFullScreen()) {
            setWindowFullscreen(false);
            return;
        }
        goBack();
    }
    else if (event->key() == Qt::Key_Space || event->key() == Qt::Key_Return
             || event->key() == Qt::Key_Right || event->key() == Qt::Key_Down)
        stepForward();
    else if (event->key() == Qt::Key_Backspace || event->key() == Qt::Key_Left
             || event->key() == Qt::Key_Up)
        stepBack();
    else if (event->key() == Qt::Key_BracketLeft || event->key() == Qt::Key_PageUp) {
        if (m_chapterIndex > 0)
            loadChapter(m_chapterIndex - 1);
    } else if (event->key() == Qt::Key_BracketRight || event->key() == Qt::Key_PageDown) {
        if (m_chapterIndex + 1 < m_pack.chapters.size())
            loadChapter(m_chapterIndex + 1);
    } else if (event->key() == Qt::Key_1)
        setViewMode(0);
    else if (event->key() == Qt::Key_2)
        setViewMode(1);
    else
        QWidget::keyPressEvent(event);
}

bool StoryPlayer::atChapterEnd() const
{
    return !m_beats.isEmpty() && m_beatIndex >= m_beats.size() - 1;
}

QString StoryPlayer::chapterRowLabel(int index) const
{
    if (index < 0 || index >= m_pack.chapters.size())
        return {};
    const EventChapter &c = m_pack.chapters.at(index);
    QString s = c.storyCode;
    if (!c.storyName.isEmpty()) {
        if (!s.isEmpty())
            s += QStringLiteral("  ");
        s += c.storyName;
    }
    if (!c.avgTag.isEmpty()) {
        if (!s.isEmpty())
            s += QStringLiteral("  ");
        s += c.avgTag;
    }
    return s;
}

void StoryPlayer::updateProgressChip()
{
    const bool ended = atChapterEnd();
    QString text;
    if (m_beats.isEmpty())
        text = {};
    else
        text = QStringLiteral("%1 / %2").arg(m_beatIndex + 1).arg(m_beats.size());
    if (ended) {
        const bool last = m_chapterIndex + 1 >= m_pack.chapters.size();
        text += last ? QStringLiteral("    已是最后一章")
                     : QStringLiteral("    本章结束");
    }
    const char *style = ended ? kProgressEnd : kProgressIdle;
    const QString tip = ended ? QStringLiteral("打开章节索引，跳转下一章")
                              : QStringLiteral("本章进度");
    auto apply = [&](QPushButton *b) {
        if (!b)
            return;
        b->setText(text);
        b->setStyleSheet(QString::fromUtf8(style));
        b->setToolTip(tip);
        b->setCursor(ended ? Qt::PointingHandCursor : Qt::ArrowCursor);
    };
    apply(m_btnProgress);
    apply(m_dossierProgress);
}

void StoryPlayer::onProgressClicked()
{
    if (!atChapterEnd())
        return;
    setChapterIndexOpen(!m_indexOpen);
}

void StoryPlayer::setChapterIndexOpen(bool open)
{
    if (open && !atChapterEnd())
        open = false;
    if (open)
        rebuildChapterIndexPanel();
    m_indexOpen = open;
    if (m_chapterIndexPanel)
        m_chapterIndexPanel->setVisible(open && isVisible() && !m_chromeHidden);
    layoutChrome();
}

void StoryPlayer::rebuildChapterIndexPanel()
{
    if (!m_indexList)
        return;
    QVBoxLayout *lay = qobject_cast<QVBoxLayout *>(m_indexList->layout());
    if (lay) {
        QLayoutItem *it = nullptr;
        while ((it = lay->takeAt(0))) {
            if (QWidget *w = it->widget())
                w->deleteLater();
            delete it;
        }
    } else {
        lay = new QVBoxLayout(m_indexList);
        lay->setContentsMargins(8, 6, 8, 8);
        lay->setSpacing(4);
    }

    const bool hasNext = m_chapterIndex + 1 < m_pack.chapters.size();
    if (m_indexHead)
        m_indexHead->setText(QStringLiteral("章节索引"));
    if (m_indexHint) {
        m_indexHint->setText(hasNext ? QStringLiteral("本章已结束，可跳转下一章或回看其它片段")
                                     : QStringLiteral("已是最后一章，可回看前面的片段"));
    }
    if (m_indexNextWrap)
        m_indexNextWrap->setVisible(hasNext);
    if (m_btnIndexNext) {
        if (hasNext) {
            m_btnIndexNext->setText(QStringLiteral("下一章    ") + chapterRowLabel(m_chapterIndex + 1));
            const int dest = m_chapterIndex + 1;
            m_btnIndexNext->disconnect();
            connect(m_btnIndexNext, &QPushButton::clicked, this, [this, dest]() {
                setChapterIndexOpen(false);
                loadChapter(dest);
            });
        }
    }

    for (int i = 0; i < m_pack.chapters.size(); ++i) {
        auto *row = new QPushButton(m_indexList);
        row->setCursor(Qt::PointingHandCursor);
        row->setFocusPolicy(Qt::NoFocus);
        row->setMinimumHeight((i == m_chapterIndex + 1) ? 40 : 32);
        QString lab = chapterRowLabel(i);
        if (i == m_chapterIndex)
            lab += QStringLiteral("    当前");
        else if (i == m_chapterIndex + 1)
            lab += QStringLiteral("    下一章");
        row->setText(lab);
        if (i == m_chapterIndex + 1)
            row->setStyleSheet(QString::fromUtf8(kIndexNextList));
        else if (i == m_chapterIndex)
            row->setStyleSheet(QString::fromUtf8(kIndexCurrent));
        else
            row->setStyleSheet(QString::fromUtf8(kIndexRow));
        connect(row, &QPushButton::clicked, this, [this, i]() {
            setChapterIndexOpen(false);
            loadChapter(i);
        });
        lay->addWidget(row);
    }
    lay->addStretch(1);
    m_indexList->adjustSize();
}

int StoryPlayer::transcriptTargetScroll() const
{
    if (!m_transcript || !m_transcriptArea)
        return 0;
    QScrollBar *bar = m_transcriptArea->verticalScrollBar();
    if (!bar)
        return 0;
    const int viewH = m_transcriptArea->viewport() ? m_transcriptArea->viewport()->height()
                                                   : m_transcriptArea->height();
    const int y = m_transcript->currentY();
    return qBound(bar->minimum(), y - viewH / 3, bar->maximum());
}

void StoryPlayer::stopTranscriptScrollAnim()
{
    m_transcriptAnimActive = false;
    if (m_transcriptScrollTimer)
        m_transcriptScrollTimer->stop();
}

void StoryPlayer::scrollTranscriptToCurrent(bool instant)
{
    if (m_viewMode != 1 || !m_transcriptArea || m_userDraggingScroll)
        return;
    QScrollBar *bar = m_transcriptArea->verticalScrollBar();
    if (!bar)
        return;
    const int target = transcriptTargetScroll();
    if (instant || !m_autoPlay) {
        stopTranscriptScrollAnim();
        m_settingScroll = true;
        bar->setValue(target);
        m_settingScroll = false;
        return;
    }
    m_scrollAnimFrom = bar->value();
    m_scrollAnimTo = target;
    m_scrollAnimMs = qMax(180, autoIntervalMs());
    if (m_scrollAnimFrom == m_scrollAnimTo) {
        stopTranscriptScrollAnim();
        return;
    }
    m_scrollAnimClock.restart();
    m_transcriptAnimActive = true;
    if (m_transcriptScrollTimer)
        m_transcriptScrollTimer->start();
}

void StoryPlayer::tickTranscriptScroll()
{
    if (!m_transcriptAnimActive || !m_transcriptArea)
        return;
    QScrollBar *bar = m_transcriptArea->verticalScrollBar();
    if (!bar) {
        stopTranscriptScrollAnim();
        return;
    }
    const int dur = qMax(1, m_scrollAnimMs);
    const qreal t = qMin(1.0, m_scrollAnimClock.elapsed() / double(dur));
    const int val = m_scrollAnimFrom + int(qRound((m_scrollAnimTo - m_scrollAnimFrom) * t));
    m_settingScroll = true;
    bar->setValue(val);
    m_settingScroll = false;
    if (t >= 1.0)
        stopTranscriptScrollAnim();
}

int StoryPlayer::beatAtTranscriptScroll(int scrollValue) const
{
    if (!m_transcript || !m_transcriptArea)
        return -1;
    const int viewH = m_transcriptArea->viewport() ? m_transcriptArea->viewport()->height()
                                                   : m_transcriptArea->height();
    return m_transcript->beatAtY(scrollValue + viewH / 3);
}

void StoryPlayer::onTranscriptSliderMoved(int value)
{
    if (!m_userDraggingScroll || m_settingScroll)
        return;
    const int beat = beatAtTranscriptScroll(value);
    if (beat < 0 || beat == m_beatIndex)
        return;
    showBeat(beat);
}

void StoryPlayer::captureDebugScreenshots(const QString &dir, const QString &stamp)
{
    QDir().mkpath(dir);
    setChromeHidden(false);
    setSpeedMenuOpen(false);
    setAutoPlay(false);
    setAutoSpeed(1);
    if (m_pack.timelineId.isEmpty() && m_store)
        openEvent(QStringLiteral("SideStory-登临意"));
    if (!jumpToChapter(QStringLiteral("塞上春来"), QStringLiteral("行动后")))
        jumpToChapter(QStringLiteral("塞上春来"));
    if (!jumpToLineContains(QStringLiteral("宗师小心"))) {
        for (int i = 0; i < m_beats.size(); ++i) {
            const Visual &v = m_beats.at(i).vis;
            const int n = int(v.left.on) + int(v.mid.on) + int(v.right.on);
            if (n >= 3) {
                showBeat(i);
                break;
            }
        }
    }

    auto save = [this, &dir, &stamp](const QString &name) {
        layoutChrome();
        QCoreApplication::processEvents();
        if (m_stage)
            m_stage->repaint();
        QCoreApplication::processEvents();
        const QString path = dir + QLatin1Char('/') + name + QLatin1Char('_') + stamp + QStringLiteral(".png");
        QWidget *shot = parentWidget() ? parentWidget() : this;
        if (window())
            shot = window();
        shot->grab().save(path, "PNG");
    };

    setViewMode(0);
    setChromeHidden(false);
    setSpeedMenuOpen(false);
    save(QStringLiteral("story_dialog"));
    save(QStringLiteral("story_dialog_rail"));
    save(QStringLiteral("story_chapter_arrows"));
    save(QStringLiteral("story_player_a"));

    setSpeedMenuOpen(true);
    save(QStringLiteral("story_dialog_speed"));
    setSpeedMenuOpen(false);

    if (m_musicOn)
        toggleMusic();
    save(QStringLiteral("story_music_mute"));
    if (!m_musicOn)
        toggleMusic();

    setViewMode(1);
    save(QStringLiteral("story_dossier"));
    save(QStringLiteral("story_player_b"));

    setViewMode(0);
    setChromeHidden(true);
    save(QStringLiteral("story_hidden"));
    save(QStringLiteral("story_hidden_dialog"));

    setViewMode(1);
    setChromeHidden(true);
    save(QStringLiteral("story_hidden_dossier"));

    setViewMode(0);
    setChromeHidden(false);
    setAutoPlay(true);
    save(QStringLiteral("story_auto_on"));
    onStageClicked();
    setChromeHidden(false);
    save(QStringLiteral("story_auto_off"));

    setWindowFullscreen(true);
    QCoreApplication::processEvents();
    save(QStringLiteral("story_fullscreen"));
    setWindowFullscreen(false);
    QCoreApplication::processEvents();

    setViewMode(1);
    setChromeHidden(false);
    setAutoPlay(false);
    if (!jumpToChapter(QStringLiteral("塞上春来"), QStringLiteral("行动后")))
        jumpToChapter(QStringLiteral("塞上春来"));
    jumpToLineContains(QStringLiteral("宗师小心"));
    QCoreApplication::processEvents();
    scrollTranscriptToCurrent(true);
    QCoreApplication::processEvents();
    save(QStringLiteral("story_dossier_third"));
    const int thirdBeat = m_beatIndex;
    onStageClicked();
    QCoreApplication::processEvents();
    scrollTranscriptToCurrent(true);
    QCoreApplication::processEvents();
    save(QStringLiteral("story_dossier_step"));
    auto scrubTo = [this, &dir, &stamp](double t, const QStringList &names) {
        if (!m_transcriptArea)
            return;
        QScrollBar *bar = m_transcriptArea->verticalScrollBar();
        if (!bar || bar->maximum() <= bar->minimum())
            return;
        const int dest = bar->minimum() + int((bar->maximum() - bar->minimum()) * t);
        m_userDraggingScroll = true;
        stopTranscriptScrollAnim();
        auto hold = [this, dest]() {
            if (!m_transcriptArea)
                return;
            if (QScrollBar *b = m_transcriptArea->verticalScrollBar()) {
                m_settingScroll = true;
                b->setValue(dest);
                m_settingScroll = false;
            }
        };
        hold();
        onTranscriptSliderMoved(dest);
        layoutChrome();
        QCoreApplication::processEvents();
        hold();
        if (m_stage)
            m_stage->repaint();
        QCoreApplication::processEvents();
        hold();
        QWidget *shot = parentWidget() ? parentWidget() : this;
        if (window())
            shot = window();
        const QPixmap pix = shot->grab();
        for (const QString &name : names) {
            const QString path = dir + QLatin1Char('/') + name + QLatin1Char('_') + stamp + QStringLiteral(".png");
            pix.save(path, "PNG");
        }
        m_userDraggingScroll = false;
    };
    scrubTo(0.06, {QStringLiteral("story_dossier_scrub_top")});
    scrubTo(0.72, {QStringLiteral("story_dossier_scrub_low"), QStringLiteral("story_dossier_scrub")});
    setChromeHidden(true);
    QCoreApplication::processEvents();
    save(QStringLiteral("story_hidden_dossier"));
    setChromeHidden(false);
    if (thirdBeat >= 0)
        showBeat(thirdBeat);

    setViewMode(0);
    setChromeHidden(false);
    setAutoPlay(false);
    if (!jumpToChapter(QStringLiteral("塞上春来"), QStringLiteral("行动后")))
        jumpToChapter(QStringLiteral("塞上春来"));
    if (!m_beats.isEmpty())
        showBeat(m_beats.size() - 1);
    setChapterIndexOpen(false);
    QCoreApplication::processEvents();
    save(QStringLiteral("story_chapter_end"));
    setChapterIndexOpen(true);
    QCoreApplication::processEvents();
    save(QStringLiteral("story_chapter_index"));
    setChapterIndexOpen(false);
    QCoreApplication::processEvents();
    if (!jumpToChapter(QStringLiteral("沙海黄尘"), QStringLiteral("行动前"))) {
        if (m_chapterIndex + 1 < m_pack.chapters.size())
            loadChapter(m_chapterIndex + 1);
    }
    QCoreApplication::processEvents();
    save(QStringLiteral("story_chapter_next"));

    QFile bgm(dir + QStringLiteral("/story_bgm_status_") + stamp + QStringLiteral(".txt"));
    if (bgm.open(QIODevice::WriteOnly | QIODevice::Text)) {
        const QByteArray report = m_music ? m_music->debugReport().toUtf8()
                                          : QByteArrayLiteral("no music engine\n");
        bgm.write(report);
        bgm.write("\nautoMul=");
        bgm.write(QByteArray::number(m_autoMul));
        bgm.write("\nautoPlay=");
        bgm.write(m_autoPlay ? "true" : "false");
        bgm.write("\nautoBaseMs=3000");
        bgm.write("\nchromeWake=clickRevealOnly");
        bgm.write("\nedgeWake=removed");
        bgm.write("\nchapterIndex=ok");
        bgm.write("\ntranscriptAnchor=upperThird");
        bgm.write("\nscrollbarJump=ok");
        bgm.write("\ntranscriptScroll=smoothAuto\n");
    }

    QFile done(dir + QStringLiteral("/story_player_capture_done_") + stamp + QStringLiteral(".txt"));
    if (done.open(QIODevice::WriteOnly | QIODevice::Text)) {
        done.write(QByteArrayLiteral("ok\n"));
        if (m_music)
            done.write(m_music->debugReport().toUtf8());
    }
}

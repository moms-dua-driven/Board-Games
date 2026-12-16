#include <QApplication>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QInputDialog>
#include <QMessageBox>
#include <QTimer>
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QLinearGradient>
#include <QRadialGradient>
#include <QFont>

#include <memory>
#include <vector>
#include <string>
#include <functional>
#include <optional>
#include <algorithm>
#include <array>
#include <cmath>
#include <cctype>
#include <random>

#include "BoardGame_Framework.h"

// Available game files (implemented in src/include):
#include "XO_Game.h"
#include "khamsa.h"
#include "word_tictactoe.h"
#include "Numerical.h"
#include "SUS.h"
#include "Four in a row.h"
#include "MisereXO.h"
#include "Pyramid.h"
#include "InfinityXO.h"
#include "MemoryXO.h"
#include "DiamondXO.h"

// Not implemented yet (no matching header/source):
// #include "FourByFour_XO.h"
// #include "Obstacles_XO.h"
// #include "Ultimate_XO.h"

enum class InputMode {
    STANDARD_XO,
    LETTER_INPUT,
    NUMBER_INPUT,
    MOVE_PIECE
};

struct GameEntry {
    QString title;
    InputMode input_mode;
    char p1_symbol;
    char p2_symbol;
    std::function<std::shared_ptr<bgf::Board<char>>()> create_board;
    std::function<std::shared_ptr<bgf::Player<char>>(int typeIdx, const std::string& name, char sym)> create_player;
};

// ==================== Animation helper functions ====================
static inline float clamp01(float x) {
    return x < 0.0f ? 0.0f : (x > 1.0f ? 1.0f : x);
}

static inline float easeOutBack(float t) {
    t = clamp01(t);
    const float c1 = 1.70158f;
    const float c3 = c1 + 1.0f;
    return 1.0f + c3 * std::pow(t - 1.0f, 3.0f) + c1 * std::pow(t - 1.0f, 2.0f);
}

// ==================== Professional board canvas (60 FPS + win effects) ====================
class BoardCanvasWidget : public QWidget {
public:
    std::function<void(int, int)> onCellClicked;

    BoardCanvasWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setMouseTracking(true);
        setMinimumSize(380, 380);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

        animTimer = new QTimer(this);
        connect(animTimer, &QTimer::timeout, this, [this]() { tick(); });
        animTimer->start(16); // ~60 FPS
    }

    void resetBoard(int r, int c, InputMode m) {
        rows = r;
        cols = c;
        mode = m;
        grid.assign(rows, std::vector<char>(cols, ' '));
        cellScale.assign(rows, std::vector<float>(cols, 1.0f));
        cellAnimating.assign(rows, std::vector<bool>(cols, false));
        hoverR = -1;
        hoverC = -1;
        selectedCell = std::nullopt;
        gameOver = false;
        isVictory = false;
        winLines.clear();
        particles.clear();
        winAnimProgress = 0.0f;
        shockwaveProgress = 0.0f;
        update();
    }

    void syncBoard(const std::vector<std::vector<char>>& newMatrix,
                   char currentPlayerSym,
                   bool isHumanTurn,
                   bool over,
                   bool victory,
                   std::optional<std::pair<int, int>> selected) {
        bool triggerVictoryFx = (over && victory && !gameOver);

        for (int r = 0; r < rows && r < (int)newMatrix.size(); ++r) {
            for (int c = 0; c < cols && c < (int)newMatrix[r].size(); ++c) {
                char oldCh = grid[r][c];
                char newCh = newMatrix[r][c];
                if (oldCh != newCh && newCh != ' ' && newCh != '\0' && newCh != '#' && newCh != '.') {
                    cellScale[r][c] = 0.0f;
                    cellAnimating[r][c] = true;
                }
                grid[r][c] = newCh;
            }
        }

        currentSym = currentPlayerSym;
        humanTurn = isHumanTurn;
        selectedCell = selected;
        gameOver = over;
        isVictory = victory;

        if (triggerVictoryFx) {
            detectWinLines();
            spawnConfetti();
            winAnimProgress = 0.0f;
            shockwaveProgress = 0.01f;
        }
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        computeLayout();

        // Board area background (dark glass card)
        QRectF boardBgRect(boardX - 14, boardY - 14, boardW + 28, boardH + 28);
        QPainterPath bgPath;
        bgPath.addRoundedRect(boardBgRect, 20, 20);
        p.fillPath(bgPath, QColor(20, 27, 45, 210));
        p.setPen(QPen(QColor(56, 189, 248, 45), 1.5));
        p.drawPath(bgPath);

        // Light wave on win
        if (shockwaveProgress > 0.0f && shockwaveProgress < 1.0f) {
            float maxRad = std::max(boardW, boardH) * 0.78f;
            float rad = shockwaveProgress * maxRad;
            int alpha = (int)((1.0f - shockwaveProgress) * 160);
            QPen wavePen(QColor(250, 204, 21, alpha), 6.0f * (1.0f - shockwaveProgress) + 1.5f);
            p.setPen(wavePen);
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(QPointF(width() / 2.0, height() / 2.0), rad, rad);
        }

        // Draw cells
        float radius = std::clamp(cellSize * 0.16f, 6.0f, 16.0f);
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                char ch = grid[r][c];
                if (ch == '#' || ch == '.') continue; // Hide cells outside the board shape (Pyramid/Diamond)

                QRectF rect = cellRect(r, c);
                bool isEmpty = (ch == ' ' || ch == '\0');
                bool isObstacle = (ch == '!' || ch == '*');
                bool isHovered = (!gameOver && humanTurn && r == hoverR && c == hoverC);
                bool isSelected = (selectedCell.has_value() && selectedCell->first == r && selectedCell->second == c);
                bool isWinCell = isCellOnWinLine(r, c);

                // Cell colors
                QColor fill(30, 41, 59);
                QColor border(51, 65, 85);
                qreal borderW = 1.6;

                if (isObstacle) {
                    fill = QColor(15, 23, 42);
                    border = QColor(71, 85, 105);
                } else if (isWinCell) {
                    float pulse = 0.5f + 0.5f * std::sin(elapsed * 7.0f);
                    fill = QColor(
                        (int)(30 + 25 * pulse),
                        (int)(65 + 55 * pulse),
                        (int)(55 + 35 * pulse)
                        );
                    border = QColor(52, 211, 153, (int)(180 + 75 * pulse));
                    borderW = 2.6;
                } else if (isSelected) {
                    float pulse = 0.5f + 0.5f * std::sin(elapsed * 8.0f);
                    fill = QColor(66, 56, 28);
                    border = QColor(250, 204, 21, (int)(180 + 75 * pulse));
                    borderW = 3.0;
                } else if (isHovered && (isEmpty || (mode == InputMode::MOVE_PIECE && ch == currentSym))) {
                    fill = QColor(43, 57, 84);
                    border = QColor(56, 189, 248, 200);
                    borderW = 2.2;
                }

                QPainterPath cellPath;
                cellPath.addRoundedRect(rect, radius, radius);
                p.fillPath(cellPath, fill);
                p.setPen(QPen(border, borderW));
                p.drawPath(cellPath);

                // Draw obstacle
                if (isObstacle) {
                    p.setPen(QPen(QColor(100, 116, 139, 140), 2.5, Qt::SolidLine, Qt::RoundCap));
                    float m = cellSize * 0.28f;
                    p.drawLine(QPointF(rect.left() + m, rect.top() + m), QPointF(rect.right() - m, rect.bottom() - m));
                    p.drawLine(QPointF(rect.right() - m, rect.top() + m), QPointF(rect.left() + m, rect.bottom() - m));
                    continue;
                }

                // Draw light ghost symbol on hover (classic games)
                if (isEmpty && isHovered && mode == InputMode::STANDARD_XO) {
                    p.save();
                    p.setOpacity(0.25);
                    drawSymbol(p, rect, currentSym, 0.85f, false);
                    p.restore();
                }

                // Draw actual symbol with pop-in animation
                if (!isEmpty) {
                    float s = cellAnimating[r][c] ? easeOutBack(cellScale[r][c]) : 1.0f;
                    if (isWinCell) {
                        s *= (1.0f + 0.06f * std::sin(elapsed * 7.0f));
                    }
                    drawSymbol(p, rect, ch, s, true);
                }
            }
        }

        // Extra grid lines for Ultimate Tic-Tac-Toe (9x9)
        if (rows == 9 && cols == 9) {
            p.setPen(QPen(QColor(148, 163, 184, 170), 3.0, Qt::SolidLine, Qt::RoundCap));
            for (int k = 1; k <= 2; ++k) {
                float x = boardX + k * 3 * (cellSize + gap) - gap / 2.0f;
                float y = boardY + k * 3 * (cellSize + gap) - gap / 2.0f;
                p.drawLine(QPointF(x, boardY), QPointF(x, boardY + boardH));
                p.drawLine(QPointF(boardX, y), QPointF(boardX + boardW, y));
            }
        }

        // Draw animated neon win beam
        if (!winLines.empty() && winAnimProgress > 0.0f) {
            float t = clamp01(winAnimProgress);
            float pulse = 0.65f + 0.35f * std::sin(elapsed * 9.0f);
            for (const auto& L : winLines) {
                QPointF a = cellRect(L.r1, L.c1).center();
                QPointF b = cellRect(L.r2, L.c2).center();
                QPointF cur(a.x() + (b.x() - a.x()) * t, a.y() + (b.y() - a.y()) * t);

                // Outer glow halo
                QPen glowOuter(QColor(250, 204, 21, (int)(75 * pulse)), std::max(14.0f, cellSize * 0.22f), Qt::SolidLine, Qt::RoundCap);
                p.setPen(glowOuter);
                p.drawLine(a, cur);

                // Middle glow
                QPen glowMid(QColor(253, 224, 71, (int)(150 * pulse)), std::max(8.0f, cellSize * 0.12f), Qt::SolidLine, Qt::RoundCap);
                p.setPen(glowMid);
                p.drawLine(a, cur);

                // Bright white beam core
                QPen core(QColor(255, 255, 240), std::max(3.5f, cellSize * 0.055f), Qt::SolidLine, Qt::RoundCap);
                p.setPen(core);
                p.drawLine(a, cur);
            }
        }

        // Draw celebration confetti
        for (const auto& pt : particles) {
            if (pt.life <= 0.0f) continue;
            p.save();
            p.translate(pt.x, pt.y);
            p.rotate(pt.angle);
            QColor col = pt.color;
            col.setAlphaF(clamp01(pt.life));
            p.setBrush(col);
            p.setPen(Qt::NoPen);
            p.drawRoundedRect(QRectF(-pt.size / 2.0, -pt.size * 0.3, pt.size, pt.size * 0.6), 1.5, 1.5);
            p.restore();
        }
    }

    void mouseMoveEvent(QMouseEvent* event) override {
        auto cell = hitTest(event->pos());
        int nr = cell ? cell->first : -1;
        int nc = cell ? cell->second : -1;
        if (nr != hoverR || nc != hoverC) {
            hoverR = nr;
            hoverC = nc;
            setCursor((nr >= 0 && !gameOver && humanTurn) ? Qt::PointingHandCursor : Qt::ArrowCursor);
            update();
        }
    }

    void leaveEvent(QEvent*) override {
        if (hoverR != -1 || hoverC != -1) {
            hoverR = -1;
            hoverC = -1;
            setCursor(Qt::ArrowCursor);
            update();
        }
    }

    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() != Qt::LeftButton) return;
        auto cell = hitTest(event->pos());
        if (cell && onCellClicked) {
            onCellClicked(cell->first, cell->second);
        }
    }

private:
    struct WinLine {
        int r1, c1, r2, c2;
    };

    struct Particle {
        float x, y, vx, vy;
        float angle, vAngle;
        float size, life;
        QColor color;
    };

    QTimer* animTimer = nullptr;
    int rows = 3, cols = 3;
    InputMode mode = InputMode::STANDARD_XO;
    char currentSym = 'X';
    bool humanTurn = true;
    bool gameOver = false;
    bool isVictory = false;

    std::vector<std::vector<char>> grid;
    std::vector<std::vector<float>> cellScale;
    std::vector<std::vector<bool>> cellAnimating;
    std::optional<std::pair<int, int>> selectedCell;

    std::vector<WinLine> winLines;
    std::vector<Particle> particles;

    int hoverR = -1, hoverC = -1;
    float elapsed = 0.0f;
    float winAnimProgress = 0.0f;
    float shockwaveProgress = 0.0f;

    float cellSize = 80.0f, gap = 8.0f;
    float boardX = 0.0f, boardY = 0.0f, boardW = 0.0f, boardH = 0.0f;

    void computeLayout() {
        float pad = 22.0f;
        float availW = std::max(100.0f, (float)width() - pad * 2.0f);
        float availH = std::max(100.0f, (float)height() - pad * 2.0f);
        gap = (std::max(rows, cols) >= 7) ? 5.0f : 9.0f;

        float cw = (availW - gap * (cols - 1)) / cols;
        float ch = (availH - gap * (rows - 1)) / rows;
        cellSize = std::max(18.0f, std::min(cw, ch));

        boardW = cellSize * cols + gap * (cols - 1);
        boardH = cellSize * rows + gap * (rows - 1);
        boardX = ((float)width() - boardW) / 2.0f;
        boardY = ((float)height() - boardH) / 2.0f;
    }

    QRectF cellRect(int r, int c) const {
        return QRectF(
            boardX + c * (cellSize + gap),
            boardY + r * (cellSize + gap),
            cellSize,
            cellSize
            );
    }

    std::optional<std::pair<int, int>> hitTest(const QPoint& pt) const {
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                char ch = grid[r][c];
                if (ch == '#' || ch == '.') continue;
                if (cellRect(r, c).contains(pt)) {
                    return std::make_pair(r, c);
                }
            }
        }
        return std::nullopt;
    }

    void drawSymbol(QPainter& p, const QRectF& rect, char ch, float scale, bool glow) {
        if (scale <= 0.01f) return;
        QPointF center = rect.center();

        if (ch == 'X') {
            QColor neon(56, 189, 248); // Cyan Neon
            float half = rect.width() * 0.27f * scale;
            float baseW = std::max<float>(4.5f, rect.width() * 0.105f);

            if (glow) {
                p.setPen(QPen(QColor(56, 189, 248, 55), baseW * 2.2f, Qt::SolidLine, Qt::RoundCap));
                p.drawLine(QPointF(center.x() - half, center.y() - half), QPointF(center.x() + half, center.y() + half));
                p.drawLine(QPointF(center.x() + half, center.y() - half), QPointF(center.x() - half, center.y() + half));
            }
            p.setPen(QPen(neon, baseW, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(QPointF(center.x() - half, center.y() - half), QPointF(center.x() + half, center.y() + half));
            p.drawLine(QPointF(center.x() + half, center.y() - half), QPointF(center.x() - half, center.y() + half));

            p.setPen(QPen(QColor(224, 242, 254, 190), baseW * 0.35f, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(QPointF(center.x() - half, center.y() - half), QPointF(center.x() + half, center.y() + half));
            p.drawLine(QPointF(center.x() + half, center.y() - half), QPointF(center.x() - half, center.y() + half));
        }
        else if (ch == 'O') {
            QColor neon(251, 113, 133); // Coral Rose Neon
            float rad = rect.width() * 0.29f * scale;
            float baseW = std::max<float>(4.5f, rect.width() * 0.105f);
            p.setBrush(Qt::NoBrush);

            if (glow) {
                p.setPen(QPen(QColor(251, 113, 133, 55), baseW * 2.2f));
                p.drawEllipse(center, rad, rad);
            }
            p.setPen(QPen(neon, baseW));
            p.drawEllipse(center, rad, rad);

            p.setPen(QPen(QColor(255, 228, 230, 190), baseW * 0.35f));
            p.drawEllipse(center, rad, rad);
        }
        else {
            // Letters or numbers (Word / Numerical / SUS)
            QColor col(250, 204, 21); // Golden Glow
            if (ch == 'S') col = QColor(56, 189, 248);
            else if (ch == 'U') col = QColor(251, 113, 133);
            else if (std::isdigit((unsigned char)ch)) {
                col = ((ch - '0') % 2 != 0) ? QColor(56, 189, 248) : QColor(251, 113, 133);
            }

            p.save();
            p.translate(center);
            p.scale(scale, scale);

            int fontPx = std::max(14, (int)(rect.width() * 0.54f));
            QFont f("Segoe UI", -1, QFont::Black);
            f.setPixelSize(fontPx);
            p.setFont(f);

            QRectF local(-rect.width() / 2.0, -rect.height() / 2.0, rect.width(), rect.height());
            if (glow) {
                p.setPen(QColor(col.red(), col.green(), col.blue(), 80));
                p.drawText(local.translated(0, 2), Qt::AlignCenter, QString(QChar(ch)));
            }
            p.setPen(col);
            p.drawText(local, Qt::AlignCenter, QString(QChar(ch)));
            p.restore();
        }
    }

    void detectWinLines() {
        winLines.clear();
        if (mode != InputMode::STANDARD_XO && mode != InputMode::MOVE_PIECE) return;

        int targetLen = (rows == 6 && cols == 7) ? 4 : 3;
        if (rows == 5 && cols == 5) return; // In 5x5, win is by number of 3-in-a-rows, not a single line

        const int dr[4] = {0, 1, 1, 1};
        const int dc[4] = {1, 0, 1, -1};

        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                char a = grid[r][c];
                if (a == ' ' || a == '\0' || a == '#' || a == '.' || a == '!' || a == '*') continue;
                for (int d = 0; d < 4; ++d) {
                    int er = r + dr[d] * (targetLen - 1);
                    int ec = c + dc[d] * (targetLen - 1);
                    if (er < 0 || er >= rows || ec < 0 || ec >= cols) continue;
                    bool ok = true;
                    for (int k = 1; k < targetLen; ++k) {
                        if (grid[r + dr[d] * k][c + dc[d] * k] != a) {
                            ok = false;
                            break;
                        }
                    }
                    if (ok) {
                        winLines.push_back({r, c, er, ec});
                        return;
                    }
                }
            }
        }
    }

    bool isCellOnWinLine(int r, int c) const {
        for (const auto& L : winLines) {
            int dr = L.r2 - L.r1;
            int dc = L.c2 - L.c1;
            int steps = std::max(std::abs(dr), std::abs(dc));
            if (steps == 0) continue;
            for (int k = 0; k <= steps; ++k) {
                int rr = L.r1 + (dr * k) / steps;
                int cc = L.c1 + (dc * k) / steps;
                if (rr == r && cc == c) return true;
            }
        }
        return false;
    }

    void spawnConfetti() {
        particles.clear();
        static std::mt19937 rng(std::random_device{}());
        std::uniform_real_distribution<float> angleDist(0.0f, 6.28318f);
        std::uniform_real_distribution<float> speedDist(2.5f, 11.5f);
        std::uniform_real_distribution<float> sizeDist(6.0f, 13.0f);
        std::uniform_real_distribution<float> rotDist(-12.0f, 12.0f);

        const std::vector<QColor> palette = {
            QColor(56, 189, 248),  // Cyan
            QColor(251, 113, 133), // Coral
            QColor(250, 204, 21),  // Gold
            QColor(52, 211, 153),  // Emerald
            QColor(192, 132, 252), // Purple
            QColor(255, 255, 255)  // White spark
        };

        float cx = width() / 2.0f;
        float cy = height() * 0.45f;

        for (int i = 0; i < 120; ++i) {
            float ang = angleDist(rng);
            float spd = speedDist(rng);
            Particle pt;
            pt.x = cx;
            pt.y = cy;
            pt.vx = std::cos(ang) * spd;
            pt.vy = std::sin(ang) * spd - 3.5f;
            pt.angle = ang * 57.3f;
            pt.vAngle = rotDist(rng);
            pt.size = sizeDist(rng);
            pt.life = 1.0f + (i % 5) * 0.15f;
            pt.color = palette[i % palette.size()];
            particles.push_back(pt);
        }
    }

    void tick() {
        elapsed += 0.016f;
        bool needPaint = false;

        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                if (cellAnimating[r][c]) {
                    cellScale[r][c] += 0.075f;
                    if (cellScale[r][c] >= 1.0f) {
                        cellScale[r][c] = 1.0f;
                        cellAnimating[r][c] = false;
                    }
                    needPaint = true;
                }
            }
        }

        if (!winLines.empty()) {
            if (winAnimProgress < 1.0f) {
                winAnimProgress = std::min(1.0f, winAnimProgress + 0.055f);
            }
            needPaint = true;
        }

        if (shockwaveProgress > 0.0f && shockwaveProgress < 1.0f) {
            shockwaveProgress += 0.032f;
            needPaint = true;
        }

        if (selectedCell.has_value()) {
            needPaint = true;
        }

        bool anyAlive = false;
        for (auto& pt : particles) {
            if (pt.life <= 0.0f) continue;
            pt.x += pt.vx;
            pt.y += pt.vy;
            pt.vy += 0.24f; // Gravity
            pt.vx *= 0.985f;
            pt.angle += pt.vAngle;
            pt.life -= 0.011f;
            anyAlive = true;
            needPaint = true;
        }
        if (!anyAlive && !particles.empty()) {
            particles.clear();
        }

        if (needPaint) update();
    }
};

// ==================== Main window ====================
class GameHubWindow : public QWidget {
public:
    GameHubWindow(QWidget* parent = nullptr) : QWidget(parent) {
        setWindowTitle("FCAI Board Games Hub - Neon Edition");
        resize(620, 740);
        applyDarkNeonTheme();

        registerAllGames();
        setupUI();
        startNewGame();
    }

private:
    QComboBox* gameCombo = nullptr;
    QComboBox* p1Combo = nullptr;
    QComboBox* p2Combo = nullptr;
    QPushButton* startBtn = nullptr;
    QLabel* titleLabel = nullptr;
    QLabel* statusLabel = nullptr;
    BoardCanvasWidget* canvas = nullptr;

    std::vector<GameEntry> games;
    std::unique_ptr<bgf::GameEngine<char>> engine = nullptr;
    int currentGameIdx = 0;
    int rows = 3;
    int cols = 3;
    std::optional<std::pair<int, int>> selectedCell = std::nullopt;

    bool isGameOver() const {
        return !engine || (engine->get_status() != bgf::GameStatus::IN_PROGRESS);
    }

    bool isVictoryStatus() const {
        if (!engine || !isGameOver()) return false;
        std::string msg = engine->get_status_message();
        std::string lower;
        lower.reserve(msg.size());
        for (char c : msg) lower.push_back((char)std::tolower((unsigned char)c));
        return (lower.find("draw") == std::string::npos && lower.find("tie") == std::string::npos);
    }

    void applyDarkNeonTheme() {
        setStyleSheet(R"(
            QWidget {
                background-color: #0b1120;
                color: #e2e8f0;
                font-family: 'Segoe UI', sans-serif;
                font-size: 13px;
            }
            QLabel {
                background: transparent;
                color: #94a3b8;
                font-weight: 600;
            }
            QComboBox {
                background-color: #1e293b;
                color: #f8fafc;
                border: 1.5px solid #334155;
                border-radius: 8px;
                padding: 6px 12px;
                font-weight: 600;
            }
            QComboBox:hover {
                border-color: #38bdf8;
            }
            QComboBox::drop-down {
                border: none;
                width: 24px;
            }
            QComboBox QAbstractItemView {
                background-color: #1e293b;
                color: #f8fafc;
                selection-background-color: #2563eb;
                border: 1px solid #334155;
            }
            QPushButton#NewGameBtn {
                background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #0284c7, stop:1 #2563eb);
                color: #ffffff;
                font-weight: bold;
                font-size: 13px;
                border: none;
                border-radius: 8px;
                padding: 8px 18px;
            }
            QPushButton#NewGameBtn:hover {
                background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #0ea5e9, stop:1 #3b82f6);
            }
            QPushButton#NewGameBtn:pressed {
                background-color: #1d4ed8;
            }
        )");
    }

    // ==================== Game registration ====================
    void registerAllGames() {
        games.clear();

        // 0. 3x3 Classic Tic-Tac-Toe
        games.push_back({
            "0. 3x3 Classic Tic-Tac-Toe",
            InputMode::STANDARD_XO, 'X', 'O',
            []() { return std::make_shared<XOBoard>(); },
            [](int t, const std::string& n, char s) -> std::shared_ptr<bgf::Player<char>> {
                if (t == 1) return std::make_shared<bgf::RandomPlayer<char>>(n, s);
                if (t == 2) return std::make_shared<XOMinimaxPlayer>(n, s);
                return std::make_shared<bgf::Player<char>>(n, s, bgf::PlayerType::HUMAN);
            }
        });

        // 3. 5x5 Tic-Tac-Toe
        games.push_back({
            "3. 5x5 Tic-Tac-Toe",
            InputMode::STANDARD_XO, 'X', 'O',
            []() { return std::make_shared<khamsa_board>(); },
            [](int t, const std::string& n, char s) -> std::shared_ptr<bgf::Player<char>> {
                if (t == 1) return std::make_shared<bgf::RandomPlayer<char>>(n, s);
                if (t == 2) return std::make_shared<khamsa_MinimaxPlayer>(n, s);
                return std::make_shared<bgf::Player<char>>(n, s, bgf::PlayerType::HUMAN);
            }
        });

        // 4. Word Tic-Tac-Toe
        games.push_back({
            "4. Word Tic-Tac-Toe",
            InputMode::LETTER_INPUT, '1', '2',
            []() { return std::make_shared<word_board>(); },
            [](int t, const std::string& n, char s) -> std::shared_ptr<bgf::Player<char>> {
                if (t == 1 || t == 2) return std::make_shared<bgf::RandomPlayer<char>>(n, s);
                return std::make_shared<bgf::Player<char>>(n, s, bgf::PlayerType::HUMAN);
            }
        });

        // SUS
        games.push_back({
            "SUS",
            InputMode::STANDARD_XO, 'S', 'O',
            []() { return std::make_shared<SUSBoard>(); },
            [](int t, const std::string& n, char s) -> std::shared_ptr<bgf::Player<char>> {
                if (t == 1) return std::make_shared<bgf::RandomPlayer<char>>(n, s);
                if (t == 2) return std::make_shared<SUSMinimaxPlayer>(n, s);
                return std::make_shared<bgf::Player<char>>(n, s, bgf::PlayerType::HUMAN);
            }
        });

        // Four in a Row (Connect4)
        games.push_back({
            "Four in a Row (Connect4)",
            InputMode::STANDARD_XO, 'X', 'O',
            []() { return std::make_shared<Connect4_Board>(); },
            [](int t, const std::string& n, char s) -> std::shared_ptr<bgf::Player<char>> {
                if (t == 1) return std::make_shared<bgf::RandomPlayer<char>>(n, s);
                if (t == 2) return std::make_shared<Connect4_MinimaxPlayer>(n, s);
                return std::make_shared<bgf::Player<char>>(n, s, bgf::PlayerType::HUMAN);
            }
        });

        // Misere Tic-Tac-Toe
        games.push_back({
            "Misere Tic-Tac-Toe",
            InputMode::STANDARD_XO, 'X', 'O',
            []() { return std::make_shared<MisereBoard>(); },
            [](int t, const std::string& n, char s) -> std::shared_ptr<bgf::Player<char>> {
                if (t == 1) return std::make_shared<bgf::RandomPlayer<char>>(n, s);
                if (t == 2) return std::make_shared<MisereMinimaxPlayer>(n, s);
                return std::make_shared<bgf::Player<char>>(n, s, bgf::PlayerType::HUMAN);
            }
        });

        // Pyramid Tic-Tac-Toe
        games.push_back({
            "Pyramid Tic-Tac-Toe",
            InputMode::STANDARD_XO, 'X', 'O',
            []() { return std::make_shared<PyramidBoard>(); },
            [](int t, const std::string& n, char s) -> std::shared_ptr<bgf::Player<char>> {
                if (t == 1) return std::make_shared<bgf::RandomPlayer<char>>(n, s);
                if (t == 2) return std::make_shared<PyramidMinimaxPlayer>(n, s);
                return std::make_shared<bgf::Player<char>>(n, s, bgf::PlayerType::HUMAN);
            }
        });

        // Infinity Tic-Tac-Toe
        games.push_back({
            "Infinity Tic-Tac-Toe",
            InputMode::STANDARD_XO, 'X', 'O',
            []() { return std::make_shared<InfintyXOBoard>(); },
            [](int t, const std::string& n, char s) -> std::shared_ptr<bgf::Player<char>> {
                if (t == 1) return std::make_shared<bgf::RandomPlayer<char>>(n, s);
                if (t == 2) return std::make_shared<InfintyXOMinimaxPlayer>(n, s);
                return std::make_shared<bgf::Player<char>>(n, s, bgf::PlayerType::HUMAN);
            }
        });

        // Memory Tic-Tac-Toe
        games.push_back({
            "Memory Tic-Tac-Toe",
            InputMode::STANDARD_XO, 'X', 'O',
            []() { return std::make_shared<Memory_XOBoard>(); },
            [](int t, const std::string& n, char s) -> std::shared_ptr<bgf::Player<char>> {
                if (t == 1) return std::make_shared<bgf::RandomPlayer<char>>(n, s);
                if (t == 2) return std::make_shared<Memory_XOMinimaxPlayer>(n, s);
                return std::make_shared<bgf::Player<char>>(n, s, bgf::PlayerType::HUMAN);
            }
        });

        // Diamond Tic-Tac-Toe
        games.push_back({
            "Diamond Tic-Tac-Toe",
            InputMode::STANDARD_XO, 'X', 'O',
            []() { return std::make_shared<DiamondXOBoard>(); },
            [](int t, const std::string& n, char s) -> std::shared_ptr<bgf::Player<char>> {
                if (t == 1) return std::make_shared<bgf::RandomPlayer<char>>(n, s);
                if (t == 2) return std::make_shared<DiamondXOMinimaxPlayer>(n, s);
                return std::make_shared<bgf::Player<char>>(n, s, bgf::PlayerType::HUMAN);
            }
        });

        /*
        // =========================================================================
        // Templates for remaining team games (uncomment and wire class when ready)
        // =========================================================================

        // Numerical Tic-Tac-Toe uses int board (not char) - current GUI is char-only.
        */
    }

    // ==================== UI setup ====================
    void setupUI() {
        auto* mainLayout = new QVBoxLayout(this);
        mainLayout->setSpacing(12);
        mainLayout->setContentsMargins(22, 18, 22, 20);

        // Top title
        titleLabel = new QLabel("FCAI  BOARD  GAMES  HUB");
        titleLabel->setAlignment(Qt::AlignCenter);
        titleLabel->setStyleSheet(
            "font-size: 22px; font-weight: 900; letter-spacing: 3px; color: #38bdf8; padding: 4px;"
            );
        mainLayout->addWidget(titleLabel);

        // Top control panel (card)
        auto* controlsCard = new QWidget();
        controlsCard->setStyleSheet("QWidget { background-color: #111827; border: 1px solid #1e293b; border-radius: 14px; }");
        auto* controlsLayout = new QVBoxLayout(controlsCard);
        controlsLayout->setSpacing(10);
        controlsLayout->setContentsMargins(14, 12, 14, 12);

        auto* topRow = new QHBoxLayout();
        topRow->addWidget(new QLabel("Game:"));
        gameCombo = new QComboBox();
        for (const auto& g : games) gameCombo->addItem(g.title);
        topRow->addWidget(gameCombo, 1);

        startBtn = new QPushButton("New Game");
        startBtn->setObjectName("NewGameBtn");
        startBtn->setCursor(Qt::PointingHandCursor);
        topRow->addWidget(startBtn);
        controlsLayout->addLayout(topRow);

        auto* playersRow = new QHBoxLayout();
        playersRow->addWidget(new QLabel("Player 1:"));
        p1Combo = new QComboBox();
        p1Combo->addItems({"Human", "Random", "Smart AI"});
        playersRow->addWidget(p1Combo, 1);

        playersRow->addSpacing(12);
        playersRow->addWidget(new QLabel("Player 2:"));
        p2Combo = new QComboBox();
        p2Combo->addItems({"Human", "Random", "Smart AI"});
        p2Combo->setCurrentIndex(2);
        playersRow->addWidget(p2Combo, 1);
        controlsLayout->addLayout(playersRow);

        mainLayout->addWidget(controlsCard);

        // Status bar
        statusLabel = new QLabel("Ready");
        statusLabel->setAlignment(Qt::AlignCenter);
        mainLayout->addWidget(statusLabel);

        // Professional board canvas
        canvas = new BoardCanvasWidget();
        canvas->onCellClicked = [this](int r, int c) { handleCellClick(r, c); };
        mainLayout->addWidget(canvas, 1);

        connect(startBtn, &QPushButton::clicked, this, [this]() { startNewGame(); });
        connect(gameCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { startNewGame(); });
    }

    // ==================== Start a new game ====================
    void startNewGame() {
        selectedCell = std::nullopt;
        currentGameIdx = gameCombo->currentIndex();
        int p1Type = p1Combo->currentIndex();
        int p2Type = p2Combo->currentIndex();

        const auto& entry = games[currentGameIdx];
        auto board = entry.create_board();
        rows = board->get_rows();
        cols = board->get_columns();

        auto p1 = entry.create_player(p1Type, "Player 1", entry.p1_symbol);
        auto p2 = entry.create_player(p2Type, "Player 2", entry.p2_symbol);

        std::array<std::shared_ptr<bgf::Player<char>>, 2> players{p1, p2};
        engine = std::make_unique<bgf::GameEngine<char>>(board, players, nullptr);

        canvas->resetBoard(rows, cols, entry.input_mode);
        refreshBoardUI();
        scheduleAITurnIfNeeded();
    }

    // ==================== Handle clicks ====================
    void handleCellClick(int r, int c) {
        if (isGameOver()) return;
        if (engine->get_current_player().get_type() != bgf::PlayerType::HUMAN) return;

        char moveSym = engine->get_current_player().get_symbol();
        InputMode mode = games[currentGameIdx].input_mode;

        if (mode == InputMode::LETTER_INPUT) {
            bool ok = false;
            QString text = QInputDialog::getText(this, "Word Tic-Tac-Toe",
                                                 "Enter a single letter (A-Z):", QLineEdit::Normal, "", &ok).trimmed().toUpper();
            if (!ok) return;
            if (text.size() != 1 || !text[0].isLetter()) {
                QMessageBox::warning(this, "Invalid Input", "Please enter one valid English letter (A-Z).");
                return;
            }
            moveSym = text[0].toLatin1();
        }
        else if (mode == InputMode::NUMBER_INPUT) {
            bool ok = false;
            QString prompt = (moveSym == '1')
                                 ? "Player 1 - Enter an ODD digit (1, 3, 5, 7, 9):"
                                 : "Player 2 - Enter an EVEN digit (2, 4, 6, 8):";
            QString text = QInputDialog::getText(this, "Numerical Tic-Tac-Toe",
                                                 prompt, QLineEdit::Normal, "", &ok).trimmed();
            if (!ok) return;
            if (text.size() != 1 || !text[0].isDigit() || text[0] == '0') {
                QMessageBox::warning(this, "Invalid Input", "Please enter a valid digit (1-9).");
                return;
            }
            moveSym = text[0].toLatin1();
        }
        else if (mode == InputMode::MOVE_PIECE) {
            const auto& mat = engine->get_board().get_display_matrix();
            if (!selectedCell.has_value()) {
                if (mat[r][c] == moveSym) {
                    selectedCell = {r, c};
                    refreshBoardUI();
                }
                return;
            } else {
                if (mat[r][c] == moveSym) {
                    selectedCell = {r, c};
                    refreshBoardUI();
                    return;
                }
                selectedCell = std::nullopt;
            }
        }

        if (engine->submit_move(bgf::Move<char>(r, c, moveSym))) {
            refreshBoardUI();
            scheduleAITurnIfNeeded();
        } else {
            QMessageBox::warning(this, "Invalid Move", "This move is not allowed by the game rules.");
        }
    }

    // ==================== AI turn ====================
    void scheduleAITurnIfNeeded() {
        if (isGameOver()) return;
        if (engine->get_current_player().get_type() == bgf::PlayerType::HUMAN) return;

        QTimer::singleShot(260, this, [this]() {
            if (isGameOver()) return;
            if (engine->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
                engine->step_ai();
                refreshBoardUI();
                scheduleAITurnIfNeeded();
            }
        });
    }

    // ==================== Refresh board and status ====================
    void refreshBoardUI() {
        if (!engine) return;

        bool over = isGameOver();
        bool victory = isVictoryStatus();
        bool humanTurn = (!over && engine->get_current_player().get_type() == bgf::PlayerType::HUMAN);
        char sym = engine->get_current_player().get_symbol();

        canvas->syncBoard(
            engine->get_board().get_display_matrix(),
            sym, humanTurn, over, victory, selectedCell
            );

        if (over) {
            QString msg = QString::fromStdString(engine->get_status_message());
            if (victory) {
                statusLabel->setText("★  " + msg + "  ★");
                statusLabel->setStyleSheet(
                    "font-size: 16px; font-weight: 800; color: #fef08a; padding: 10px; "
                    "background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #065f46, stop:0.5 #047857, stop:1 #065f46); "
                    "border: 1.5px solid #34d399; border-radius: 10px;"
                    );
            } else {
                statusLabel->setText(msg);
                statusLabel->setStyleSheet(
                    "font-size: 16px; font-weight: 800; color: #cbd5e1; padding: 10px; "
                    "background-color: #1e293b; border: 1.5px solid #64748b; border-radius: 10px;"
                    );
            }
        } else {
            QString turnText = QString("Turn: %1  (%2)")
            .arg(QString::fromStdString(engine->get_current_player().get_name()))
                .arg(QChar(sym));
            statusLabel->setText(turnText);
            QString borderCol = (sym == 'X' || sym == '1' || sym == 'S') ? "#38bdf8" : "#fb7185";
            statusLabel->setStyleSheet(QString(
                                           "font-size: 15px; font-weight: 700; color: #f8fafc; padding: 9px; "
                                           "background-color: #172033; border: 1.5px solid %1; border-radius: 10px;"
                                           ).arg(borderCol));
        }
    }
};

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    GameHubWindow window;
    window.show();
    return app.exec();
}
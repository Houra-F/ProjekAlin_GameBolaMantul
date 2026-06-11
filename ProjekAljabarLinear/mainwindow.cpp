#include "mainwindow.h"
#include <QPainter>
#include <QLinearGradient>
#include <QRadialGradient>
#include <QFont>
#include <cmath>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    score(0), lives(3), gameOver(false), gameWin(false),
    gameStarted(false), movingLeft(false), movingRight(false)
{
    setWindowTitle("Bola Memantul - Simulasi Vektor 2D");
    setFixedSize(W, H);

    gameTimer = new QTimer(this);
    connect(gameTimer, &QTimer::timeout, this, &MainWindow::updateGame);
    gameTimer->start(16);

    initGame();
}

MainWindow::~MainWindow() {}

void MainWindow::initGame()
{
    ball.position = Vector2D(W / 2.0f, H / 2.0f + 80);
    ball.velocity = Vector2D(3.5f, -4.5f);
    ball.trailCount = 0;

    paddle.position = Vector2D(W / 2.0f - paddle.width / 2.0f, H - 50);
    paddle.velocity = Vector2D(0, 0);

    score = 0;
    lives = 3;
    gameOver = false;
    gameWin  = false;
    gameStarted = false;
    movingLeft = movingRight = false;

    initBricks();
}

void MainWindow::initBricks()
{
    bricks.clear();

    QColor rowColors[] = {
        QColor(255, 70,  70),
        QColor(255, 140, 0),
        QColor(255, 220, 0),
        QColor(80,  220, 80),
        QColor(80,  160, 255),
        QColor(180, 80,  255),
    };

    int cols = 9, rows = 6;
    float brickW = 70, brickH = 22;
    float padX = 28, padY = 60;
    float gapX = 10, gapY = 8;

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            Brick b;
            b.position = Vector2D(padX + c * (brickW + gapX),
                                  padY + r * (brickH + gapY));
            b.width  = brickW;
            b.height = brickH;
            b.color  = rowColors[r];
            b.hits   = (r < 2) ? 2 : 1;
            b.active = true;
            bricks.append(b);
        }
    }
}

void MainWindow::updateGame()
{
    if (gameOver || gameWin || !gameStarted) {
        update();
        return;
    }

    float paddleSpeed = 7.0f;
    if (movingLeft)       paddle.velocity = Vector2D(-paddleSpeed, 0);
    else if (movingRight) paddle.velocity = Vector2D(paddleSpeed, 0);
    else                  paddle.velocity = Vector2D(0, 0);

    paddle.position = paddle.position + paddle.velocity;
    if (paddle.position.x < 0) paddle.position.x = 0;
    if (paddle.position.x + paddle.width > W)
        paddle.position.x = W - paddle.width;

    // Simpan jejak bola
    if (ball.trailCount < 10) {
        ball.trail[ball.trailCount][0] = (int)ball.position.x;
        ball.trail[ball.trailCount][1] = (int)ball.position.y;
        ball.trailCount++;
    } else {
        for (int i = 0; i < 9; i++) {
            ball.trail[i][0] = ball.trail[i+1][0];
            ball.trail[i][1] = ball.trail[i+1][1];
        }
        ball.trail[9][0] = (int)ball.position.x;
        ball.trail[9][1] = (int)ball.position.y;
    }

    // Penjumlahan vektor: posisi baru = posisi lama + kecepatan
    ball.position = ball.position + ball.velocity;

    // Pantul kiri/kanan
    if (ball.position.x - ball.radius < 0) {
        ball.position.x = ball.radius;
        ball.velocity.x = std::abs(ball.velocity.x);
    }
    if (ball.position.x + ball.radius > W) {
        ball.position.x = W - ball.radius;
        ball.velocity.x = -std::abs(ball.velocity.x);
    }

    // Pantul atas
    if (ball.position.y - ball.radius < 0) {
        ball.position.y = ball.radius;
        ball.velocity.y = std::abs(ball.velocity.y);
    }

    // Jatuh ke bawah
    if (ball.position.y - ball.radius > H) {
        lives--;
        if (lives <= 0) {
            gameOver = true;
        } else {
            ball.position = Vector2D(W / 2.0f, H / 2.0f + 80);
            ball.velocity = Vector2D(3.5f, -4.5f);
            ball.trailCount = 0;
            gameStarted = false;
        }
    }

    checkCollisions();
    update();
}

void MainWindow::checkCollisions()
{
    float bx = ball.position.x;
    float by = ball.position.y;
    float px = paddle.position.x;
    float py = paddle.position.y;

    // Tabrakan dengan paddle
    if (by + ball.radius >= py &&
        by - ball.radius <= py + paddle.height &&
        bx >= px - ball.radius &&
        bx <= px + paddle.width + ball.radius &&
        ball.velocity.y > 0)
    {
        ball.velocity.y = -std::abs(ball.velocity.y);

        float hitPos = (bx - (px + paddle.width / 2.0f)) / (paddle.width / 2.0f);
        ball.velocity.x = hitPos * 5.5f;

        float speed = ball.velocity.magnitude();
        if (speed < 4.5f) speed = 4.5f;
        if (speed > 8.0f) speed = 8.0f;
        Vector2D dir = ball.velocity.normalize();
        ball.velocity = dir * speed;
    }

    // Tabrakan dengan bata
    bool allDestroyed = true;
    for (auto &b : bricks) {
        if (!b.active) continue;
        allDestroyed = false;

        float bl = b.position.x, br2 = b.position.x + b.width;
        float bt = b.position.y, bb  = b.position.y + b.height;

        if (bx + ball.radius > bl && bx - ball.radius < br2 &&
            by + ball.radius > bt && by - ball.radius < bb)
        {
            b.hits--;
            if (b.hits <= 0) {
                b.active = false;
                score += 10;
            } else {
                b.color = b.color.lighter(140);
            }

            float overlapLeft   = (bx + ball.radius) - bl;
            float overlapRight  = br2 - (bx - ball.radius);
            float overlapTop    = (by + ball.radius) - bt;
            float overlapBottom = bb - (by - ball.radius);
            float minO = std::min({overlapLeft, overlapRight, overlapTop, overlapBottom});

            if (minO == overlapLeft || minO == overlapRight)
                ball.velocity.x = -ball.velocity.x;
            else
                ball.velocity.y = -ball.velocity.y;

            break;
        }
    }

    if (allDestroyed) gameWin = true;
}

void MainWindow::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    drawBackground(p);
    drawBricks(p);
    drawPaddle(p);
    drawBall(p);
    drawHUD(p);
    drawVectorInfo(p);

    if (!gameStarted && !gameOver && !gameWin) {
        p.setPen(QColor(255, 255, 255, 200));
        QFont f("Arial", 14, QFont::Bold);
        p.setFont(f);
        p.drawText(rect(), Qt::AlignCenter,
                   "Tekan SPASI untuk mulai!\n<-- --> untuk gerakkan paddle");
    }

    if (gameOver) drawGameOver(p);
    if (gameWin)  drawWin(p);
}

void MainWindow::drawBackground(QPainter &p)
{
    QLinearGradient grad(0, 0, 0, H);
    grad.setColorAt(0, bgTop);
    grad.setColorAt(1, bgBottom);
    p.fillRect(0, 0, W, H, grad);

    p.setPen(QPen(QColor(255, 255, 255, 12), 1));
    for (int x = 0; x < W; x += 40) p.drawLine(x, 0, x, H);
    for (int y = 0; y < H; y += 40) p.drawLine(0, y, W, y);
}

void MainWindow::drawBricks(QPainter &p)
{
    for (const auto &b : bricks) {
        if (!b.active) continue;

        p.setBrush(QColor(0, 0, 0, 80));
        p.setPen(Qt::NoPen);
        p.drawRoundedRect((int)b.position.x+3, (int)b.position.y+3,
                          (int)b.width, (int)b.height, 5, 5);

        QLinearGradient bg(b.position.x, b.position.y,
                           b.position.x, b.position.y + b.height);
        bg.setColorAt(0, b.color.lighter(130));
        bg.setColorAt(1, b.color.darker(120));
        p.setBrush(bg);
        p.setPen(QPen(b.color.darker(150), 1));
        p.drawRoundedRect((int)b.position.x, (int)b.position.y,
                          (int)b.width, (int)b.height, 5, 5);

        p.setBrush(QColor(255, 255, 255, 40));
        p.setPen(Qt::NoPen);
        p.drawRoundedRect((int)b.position.x+4, (int)b.position.y+2,
                          (int)b.width-8, (int)b.height/2-2, 3, 3);

        if (b.hits >= 2) {
            p.setPen(QColor(255, 255, 255, 200));
            QFont f("Arial", 8, QFont::Bold);
            p.setFont(f);
            p.drawText((int)b.position.x, (int)b.position.y,
                       (int)b.width, (int)b.height, Qt::AlignCenter, "**");
        }
    }
}

void MainWindow::drawPaddle(QPainter &p)
{
    float px = paddle.position.x, py = paddle.position.y;
    float pw = paddle.width,      ph = paddle.height;

    p.setBrush(QColor(0, 0, 0, 100));
    p.setPen(Qt::NoPen);
    p.drawRoundedRect((int)px+4, (int)py+4, (int)pw, (int)ph, 7, 7);

    QLinearGradient pg(px, py, px, py+ph);
    pg.setColorAt(0,   QColor(130, 220, 255));
    pg.setColorAt(0.5, QColor(50,  170, 255));
    pg.setColorAt(1,   QColor(20,  100, 200));
    p.setBrush(pg);
    p.setPen(QPen(QColor(180, 240, 255), 1.5));
    p.drawRoundedRect((int)px, (int)py, (int)pw, (int)ph, 7, 7);

    p.setBrush(QColor(255, 255, 255, 60));
    p.setPen(Qt::NoPen);
    p.drawRoundedRect((int)px+6, (int)py+2, (int)pw-12, (int)ph/2, 4, 4);
}

void MainWindow::drawBall(QPainter &p)
{
    // Jejak bola
    for (int i = 0; i < ball.trailCount; i++) {
        float alpha = (float)(i+1) / ball.trailCount * 120;
        float size  = ball.radius * 0.4f * ((float)(i+1) / ball.trailCount);
        p.setBrush(QColor(255, 120, 120, (int)alpha));
        p.setPen(Qt::NoPen);
        p.drawEllipse(ball.trail[i][0]-(int)size, ball.trail[i][1]-(int)size,
                      (int)(size*2), (int)(size*2));
    }

    float bx = ball.position.x, by = ball.position.y, br = ball.radius;

    QRadialGradient glow(bx, by, br*2.5f);
    glow.setColorAt(0, QColor(255, 80, 80, 80));
    glow.setColorAt(1, QColor(255, 80, 80, 0));
    p.setBrush(glow);
    p.setPen(Qt::NoPen);
    p.drawEllipse((int)(bx-br*2.5f), (int)(by-br*2.5f), (int)(br*5), (int)(br*5));

    QRadialGradient ballGrad(bx-br*0.3f, by-br*0.3f, br);
    ballGrad.setColorAt(0,   QColor(255, 180, 180));
    ballGrad.setColorAt(0.5, QColor(255, 80,  80));
    ballGrad.setColorAt(1,   QColor(180, 20,  20));
    p.setBrush(ballGrad);
    p.setPen(QPen(QColor(255, 120, 120), 1.5));
    p.drawEllipse((int)(bx-br), (int)(by-br), (int)(br*2), (int)(br*2));

    p.setBrush(QColor(255, 255, 255, 160));
    p.setPen(Qt::NoPen);
    p.drawEllipse((int)(bx-br*0.5f), (int)(by-br*0.6f),
                  (int)(br*0.6f), (int)(br*0.4f));
}

void MainWindow::drawHUD(QPainter &p)
{
    QLinearGradient hud(0, H-32, 0, H);
    hud.setColorAt(0, QColor(0,0,0,0));
    hud.setColorAt(1, QColor(0,0,20,180));
    p.fillRect(0, H-32, W, 32, hud);

    p.setPen(QColor(255, 220, 80));
    QFont f("Arial", 13, QFont::Bold);
    p.setFont(f);
    p.drawText(18, H-10, QString("SKOR: %1").arg(score));

    p.setPen(QColor(255, 80, 80));
    QString hearts = "";
    for (int i = 0; i < lives; i++) hearts += "<3 ";
    p.drawText(W/2-40, H-10, hearts);

    p.setPen(QColor(160, 200, 255));
    QFont fl("Arial", 10);
    p.setFont(fl);
    p.drawText(W-160, H-10, "<-- --> Gerak | SPC Mulai");
}

void MainWindow::drawVectorInfo(QPainter &p)
{
    p.setBrush(QColor(0, 0, 0, 140));
    p.setPen(QPen(QColor(80, 160, 255, 150), 1));
    p.drawRoundedRect(W-210, 8, 200, 108, 8, 8);

    p.setPen(QColor(80, 200, 255));
    QFont ft("Courier New", 9, QFont::Bold);
    p.setFont(ft);
    p.drawText(W-200, 24, "INFO VEKTOR 2D");

    QFont fv("Courier New", 8);
    p.setFont(fv);

    p.setPen(QColor(200, 255, 180));
    p.drawText(W-200, 40,
               QString("Pos : (%1, %2)")
                   .arg((int)ball.position.x).arg((int)ball.position.y));

    p.drawText(W-200, 54,
               QString("Vel : (%1, %2)")
                   .arg(ball.velocity.x, 0, 'f', 1)
                   .arg(ball.velocity.y, 0, 'f', 1));

    p.setPen(QColor(255, 220, 100));
    p.drawText(W-200, 68,
               QString("|v| mag : %1").arg(ball.velocity.magnitude(), 0, 'f', 2));

    float angle = std::atan2(ball.velocity.y, ball.velocity.x) * 180.0f / M_PI;
    p.setPen(QColor(255, 160, 80));
    p.drawText(W-200, 82,
               QString("Arah    : %1 deg").arg((int)angle));

    Vector2D norm = ball.velocity.normalize();
    p.setPen(QColor(200, 180, 255));
    p.drawText(W-200, 96,
               QString("Norm : (%1, %2)")
                   .arg(norm.x, 0, 'f', 2).arg(norm.y, 0, 'f', 2));

    // Panah arah vektor di bola
    float bx = ball.position.x, by = ball.position.y;
    Vector2D arrowEnd = ball.position + ball.velocity.normalize() * 30.0f;

    p.setPen(QPen(QColor(255, 255, 0, 200), 2));
    p.drawLine((int)bx, (int)by, (int)arrowEnd.x, (int)arrowEnd.y);

    float ax = arrowEnd.x - bx, ay = arrowEnd.y - by;
    float len = std::sqrt(ax*ax + ay*ay);
    if (len > 0) {
        ax /= len; ay /= len;
        float lx = -ay*6, ly = ax*6;
        p.drawLine((int)arrowEnd.x, (int)arrowEnd.y,
                   (int)(arrowEnd.x-ax*10+lx), (int)(arrowEnd.y-ay*10+ly));
        p.drawLine((int)arrowEnd.x, (int)arrowEnd.y,
                   (int)(arrowEnd.x-ax*10-lx), (int)(arrowEnd.y-ay*10-ly));
    }
}

void MainWindow::drawGameOver(QPainter &p)
{
    p.fillRect(0, 0, W, H, QColor(0, 0, 0, 170));

    QFont f("Arial", 36, QFont::Bold);
    p.setFont(f);
    p.setPen(QColor(255, 80, 80));
    p.drawText(QRect(0, H/2-70, W, 80), Qt::AlignCenter, "GAME OVER");

    QFont f2("Arial", 16);
    p.setFont(f2);
    p.setPen(QColor(255, 220, 80));
    p.drawText(QRect(0, H/2, W, 40), Qt::AlignCenter,
               QString("Skor Akhir: %1").arg(score));

    p.setPen(QColor(180, 220, 255));
    QFont f3("Arial", 13);
    p.setFont(f3);
    p.drawText(QRect(0, H/2+50, W, 40), Qt::AlignCenter,
               "Tekan R untuk main lagi");
}

void MainWindow::drawWin(QPainter &p)
{
    p.fillRect(0, 0, W, H, QColor(0, 20, 0, 170));

    QFont f("Arial", 36, QFont::Bold);
    p.setFont(f);
    p.setPen(QColor(80, 255, 120));
    p.drawText(QRect(0, H/2-70, W, 80), Qt::AlignCenter, "SELAMAT MENANG!");

    QFont f2("Arial", 16);
    p.setFont(f2);
    p.setPen(QColor(255, 220, 80));
    p.drawText(QRect(0, H/2, W, 40), Qt::AlignCenter,
               QString("Skor: %1  |  Sisa Nyawa: %2").arg(score).arg(lives));

    p.setPen(QColor(180, 220, 255));
    QFont f3("Arial", 13);
    p.setFont(f3);
    p.drawText(QRect(0, H/2+50, W, 40), Qt::AlignCenter,
               "Tekan R untuk main lagi");
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Left)  movingLeft  = true;
    if (event->key() == Qt::Key_Right) movingRight = true;
    if (event->key() == Qt::Key_Space && !gameOver && !gameWin)
        gameStarted = true;
    if (event->key() == Qt::Key_R && (gameOver || gameWin))
        initGame();
}

void MainWindow::keyReleaseEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Left)  movingLeft  = false;
    if (event->key() == Qt::Key_Right) movingRight = false;
}
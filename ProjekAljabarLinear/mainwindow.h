#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QPainter>
#include <QKeyEvent>
#include <QVector>
#include <cmath>

// =============================================
//  STRUCT VEKTOR 2D
// =============================================
struct Vector2D {
    float x;
    float y;

    Vector2D(float x = 0, float y = 0) : x(x), y(y) {}

    Vector2D operator+(const Vector2D& other) const {
        return Vector2D(x + other.x, y + other.y);
    }
    Vector2D operator-(const Vector2D& other) const {
        return Vector2D(x - other.x, y - other.y);
    }
    Vector2D operator*(float scalar) const {
        return Vector2D(x * scalar, y * scalar);
    }
    float magnitude() const {
        return std::sqrt(x * x + y * y);
    }
    Vector2D normalize() const {
        float mag = magnitude();
        if (mag == 0) return Vector2D(0, 0);
        return Vector2D(x / mag, y / mag);
    }
};

// =============================================
//  STRUCT BOLA
// =============================================
struct Ball {
    Vector2D position;
    Vector2D velocity;
    float radius;
    QColor color;
    int trail[10][2];
    int trailCount;

    Ball() : radius(18), color(QColor(255, 80, 80)), trailCount(0) {
        for (int i = 0; i < 10; i++) { trail[i][0] = 0; trail[i][1] = 0; }
    }
};

// =============================================
//  STRUCT PADDLE
// =============================================
struct Paddle {
    Vector2D position;
    Vector2D velocity;
    float width;
    float height;
    QColor color;

    Paddle() : width(100), height(14), color(QColor(80, 200, 255)) {}
};

// =============================================
//  STRUCT BRICK
// =============================================
struct Brick {
    Vector2D position;
    float width;
    float height;
    bool active;
    QColor color;
    int hits;

    Brick() : width(70), height(22), active(true), hits(1) {}
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;

private slots:
    void updateGame();

private:
    void initGame();
    void initBricks();
    void checkCollisions();
    void drawBackground(QPainter &p);
    void drawBricks(QPainter &p);
    void drawPaddle(QPainter &p);
    void drawBall(QPainter &p);
    void drawHUD(QPainter &p);
    void drawVectorInfo(QPainter &p);
    void drawGameOver(QPainter &p);
    void drawWin(QPainter &p);

    QTimer *gameTimer;
    Ball ball;
    Paddle paddle;
    QVector<Brick> bricks;

    int score;
    int lives;
    bool gameOver;
    bool gameWin;
    bool gameStarted;
    bool movingLeft;
    bool movingRight;

    static const int W = 800;
    static const int H = 600;

    QColor bgTop    = QColor(15, 15, 40);
    QColor bgBottom = QColor(30, 10, 60);
};

#endif // MAINWINDOW_H
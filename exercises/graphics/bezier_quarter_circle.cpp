#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <sstream>
#include <string>

// macOS 使用系统自带的 GLUT，Windows 和 Linux 使用 FreeGLUT。
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#include <GLUT/glut.h>
#else
#include <GL/freeglut.h>
#endif

namespace
{
// 画布采用固定的逻辑坐标；窗口缩放时保持横纵方向的单位长度相同。
constexpr int kInitialWindowWidth = 1000;
constexpr int kInitialWindowHeight = 800;
constexpr double kCanvasWidth = 1000.0;
constexpr double kCanvasHeight = 800.0;
constexpr double kPlotOriginX = 100.0;
constexpr double kPlotOriginY = 100.0;
constexpr double kPlotScale = 480.0;
constexpr double kPi = 3.14159265358979323846;
constexpr int kSegments = 720;

struct Point
{
    double x;
    double y;
};

// 由端点、切线以及中点落在单位圆上的条件确定控制点偏移量。
const double kControlOffset = 4.0 * (std::sqrt(2.0) - 1.0) / 3.0;
const std::array<Point, 4> kControlPoints{{
    {1.0, 0.0},
    {1.0, kControlOffset},
    {kControlOffset, 1.0},
    {0.0, 1.0},
}};

// 使用课件中的 de Casteljau 算法，通过三层线性插值求三次曲线上的点。
Point evaluateBezier(double t)
{
    std::array<Point, 4> points = kControlPoints;

    for (std::size_t level = 1; level < points.size(); ++level)
    {
        for (std::size_t i = 0; i < points.size() - level; ++i)
        {
            points[i].x = (1.0 - t) * points[i].x + t * points[i + 1].x;
            points[i].y = (1.0 - t) * points[i].y + t * points[i + 1].y;
        }
    }

    return points[0];
}

// 将单位坐标转换成画布位置，只作等比例缩放和平移。
void submitPlotVertex(const Point& point)
{
    glVertex2d(kPlotOriginX + kPlotScale * point.x,
               kPlotOriginY + kPlotScale * point.y);
}

// 在逻辑画布坐标中绘制英文标注。
void drawText(double x, double y, const std::string& text)
{
    glRasterPos2d(x, y);
    for (const unsigned char character : text)
    {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, character);
    }
}

// 绘制坐标轴、箭头和刻度；两个坐标方向使用相同的比例尺。
void drawAxes()
{
    glColor3f(0.25f, 0.28f, 0.32f);
    glLineWidth(1.0f);
    glBegin(GL_LINES);
    glVertex2d(75.0, kPlotOriginY);
    glVertex2d(635.0, kPlotOriginY);
    glVertex2d(kPlotOriginX, 75.0);
    glVertex2d(kPlotOriginX, 635.0);
    glVertex2d(635.0, kPlotOriginY);
    glVertex2d(625.0, kPlotOriginY + 5.0);
    glVertex2d(635.0, kPlotOriginY);
    glVertex2d(625.0, kPlotOriginY - 5.0);
    glVertex2d(kPlotOriginX, 635.0);
    glVertex2d(kPlotOriginX - 5.0, 625.0);
    glVertex2d(kPlotOriginX, 635.0);
    glVertex2d(kPlotOriginX + 5.0, 625.0);

    for (int i = 1; i <= 4; ++i)
    {
        const double position = kPlotOriginX + kPlotScale * i / 4.0;
        glVertex2d(position, kPlotOriginY - 4.0);
        glVertex2d(position, kPlotOriginY + 4.0);
        glVertex2d(kPlotOriginX - 4.0, position);
        glVertex2d(kPlotOriginX + 4.0, position);
    }
    glEnd();

    drawText(645.0, 94.0, "x");
    drawText(94.0, 650.0, "y");
    drawText(80.0, 79.0, "0");
    const std::array<const char*, 4> labels{{"0.25", "0.5", "0.75", "1"}};
    for (std::size_t i = 0; i < labels.size(); ++i)
    {
        const double position = kPlotOriginX + kPlotScale * (i + 1) / 4.0;
        drawText(position - 14.0, 73.0, labels[i]);
        drawText(48.0, position - 6.0, labels[i]);
    }
}

// 用灰色虚线绘制 P0、P1、P2、P3 组成的控制多边形。
void drawControlPolygon()
{
    glColor3f(0.45f, 0.45f, 0.45f);
    glLineWidth(1.5f);
    glEnable(GL_LINE_STIPPLE);
    glLineStipple(1, 0x00FF);
    glBegin(GL_LINE_STRIP);
    for (const Point& point : kControlPoints)
    {
        submitPlotVertex(point);
    }
    glEnd();
    glDisable(GL_LINE_STIPPLE);
}

// 单位圆弧用三角函数独立计算，不使用 Bézier 点近似代替圆弧。
void drawCircleArc()
{
    glColor3f(0.12f, 0.35f, 0.85f);
    glLineWidth(4.0f);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= kSegments; ++i)
    {
        const double angle = 0.5 * kPi * i / kSegments;
        submitPlotVertex({std::cos(angle), std::sin(angle)});
    }
    glEnd();
}

// 两条曲线非常接近，因此用红色细虚线叠加在蓝色圆弧上，避免完全遮盖。
void drawBezierCurve()
{
    glColor3f(0.90f, 0.18f, 0.12f);
    glLineWidth(2.0f);
    glEnable(GL_LINE_STIPPLE);
    glLineStipple(1, 0x0F0F);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= kSegments; ++i)
    {
        const double t = static_cast<double>(i) / kSegments;
        submitPlotVertex(evaluateBezier(t));
    }
    glEnd();
    glDisable(GL_LINE_STIPPLE);
}

// 标出四个控制点和由递推算法实际计算的中点 P(0.5)。
void drawMarkedPoints()
{
    glColor3f(0.15f, 0.15f, 0.15f);
    glPointSize(7.0f);
    glBegin(GL_POINTS);
    for (const Point& point : kControlPoints)
    {
        submitPlotVertex(point);
    }
    glEnd();

    drawText(591.0, 111.0, "P0 (1, 0)");
    drawText(591.0, kPlotOriginY + kPlotScale * kControlOffset - 7.0, "P1 (1, k)");
    drawText(kPlotOriginX + kPlotScale * kControlOffset - 30.0, 603.0, "P2 (k, 1)");
    drawText(112.0, 603.0, "P3 (0, 1)");

    const Point midpoint = evaluateBezier(0.5);
    glColor3f(0.65f, 0.10f, 0.65f);
    glPointSize(10.0f);
    glBegin(GL_POINTS);
    submitPlotVertex(midpoint);
    glEnd();
    drawText(kPlotOriginX + kPlotScale * midpoint.x + 12.0,
             kPlotOriginY + kPlotScale * midpoint.y + 12.0,
             "M = P(0.5)");
}

// 图例中的颜色、线型与图中的对应曲线保持一致。
void drawLegend()
{
    glColor3f(0.12f, 0.35f, 0.85f);
    glLineWidth(4.0f);
    glBegin(GL_LINES);
    glVertex2d(680.0, 630.0);
    glVertex2d(725.0, 630.0);
    glEnd();
    drawText(739.0, 624.0, "Exact circle arc");

    glColor3f(0.90f, 0.18f, 0.12f);
    glLineWidth(2.0f);
    glEnable(GL_LINE_STIPPLE);
    glLineStipple(1, 0x0F0F);
    glBegin(GL_LINES);
    glVertex2d(680.0, 590.0);
    glVertex2d(725.0, 590.0);
    glEnd();
    glDisable(GL_LINE_STIPPLE);
    drawText(739.0, 584.0, "Cubic Bezier");

    glColor3f(0.45f, 0.45f, 0.45f);
    glLineWidth(1.5f);
    glEnable(GL_LINE_STIPPLE);
    glLineStipple(1, 0x00FF);
    glBegin(GL_LINES);
    glVertex2d(680.0, 550.0);
    glVertex2d(725.0, 550.0);
    glEnd();
    glDisable(GL_LINE_STIPPLE);
    drawText(739.0, 544.0, "Control polygon");

    glColor3f(0.25f, 0.28f, 0.32f);
    std::ostringstream value;
    value << std::fixed << std::setprecision(9) << "k = " << kControlOffset;
    drawText(680.0, 465.0, value.str());
    drawText(680.0, 425.0, "M = (sqrt(2)/2,");
    drawText(725.0, 397.0, "sqrt(2)/2)");
    drawText(680.0, 330.0, "Curves almost overlap.");
    drawText(680.0, 302.0, "The Bezier arc is approximate.");
}

// 显示回调：在同一坐标系中绘制圆弧、近似曲线及控制多边形。
void display()
{
    glClear(GL_COLOR_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glColor3f(0.15f, 0.18f, 0.22f);
    drawText(100.0, 730.0, "Quarter Unit Circle and Cubic Bezier Approximation");
    drawAxes();
    drawControlPolygon();
    drawCircleArc();
    drawBezierCurve();
    drawMarkedPoints();
    drawLegend();

    glColor3f(0.35f, 0.35f, 0.35f);
    drawText(100.0, 30.0, "Equal axis scale | Esc: exit");
    glFlush();
}

// 根据窗口宽高比扩展投影范围，保证单位圆不会因窗口缩放变成椭圆。
void reshape(int width, int height)
{
    width = std::max(width, 1);
    height = std::max(height, 1);
    const double aspect = static_cast<double>(width) / height;

    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    if (aspect >= kCanvasWidth / kCanvasHeight)
    {
        const double margin = (kCanvasHeight * aspect - kCanvasWidth) / 2.0;
        glOrtho(-margin, kCanvasWidth + margin, 0.0, kCanvasHeight, -1.0, 1.0);
    }
    else
    {
        const double margin = (kCanvasWidth / aspect - kCanvasHeight) / 2.0;
        glOrtho(0.0, kCanvasWidth, -margin, kCanvasHeight + margin, -1.0, 1.0);
    }

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// 键盘回调：按 Esc 退出程序。
void keyboard(unsigned char key, int, int)
{
    constexpr unsigned char kEscapeKey = 27;
    if (key == kEscapeKey)
    {
        std::exit(EXIT_SUCCESS);
    }
}

void initializeOpenGL()
{
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glDisable(GL_DEPTH_TEST);
}

} // 匿名命名空间

int main(int argc, char* argv[])
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGB | GLUT_SINGLE);
    glutInitWindowSize(kInitialWindowWidth, kInitialWindowHeight);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Quarter Circle - Cubic Bezier Approximation");

    initializeOpenGL();
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutMainLoop();

    return EXIT_SUCCESS;
}

#include <algorithm>
#include <array>
#include <cstdlib>

// macOS 使用系统自带的 GLUT，Windows 和 Linux 使用 FreeGLUT。
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#include <GLUT/glut.h>
#else
#include <GL/freeglut.h>
#endif

namespace
{
// 窗口初始尺寸和裁剪窗口范围与题目保持一致。
constexpr int kInitialWindowWidth = 600;
constexpr int kInitialWindowHeight = 400;
constexpr GLdouble kWindowLeft = -2.0;
constexpr GLdouble kWindowRight = 2.0;
constexpr GLdouble kWindowBottom = -2.0;
constexpr GLdouble kWindowTop = 2.0;
constexpr GLfloat kRotationDegrees = 90.0f;

struct Point
{
    GLfloat x;
    GLfloat y;
};

// 视口参数采用左下角位置和像素宽高，与 glViewport 的参数顺序一致。
struct Viewport
{
    GLint x;
    GLint y;
    GLsizei width;
    GLsizei height;
};

enum class ViewMode
{
    Original,
    Corrected,
};

// 保留老师给出的近似顶点坐标，不通过修改顶点或投影范围修正变形。
constexpr std::array<Point, 3> kVertices{{
    {-1.0f, -0.58f},
    {1.0f, -0.58f},
    {0.0f, 1.15f},
}};

int gWindowWidth = kInitialWindowWidth;
int gWindowHeight = kInitialWindowHeight;
ViewMode gViewMode = ViewMode::Original;

// 绘制原始三角形，旋转和视口映射交给 OpenGL 完成。
void drawTriangle()
{
    glBegin(GL_TRIANGLES);
    for (const Point& vertex : kVertices)
    {
        glVertex2f(vertex.x, vertex.y);
    }
    glEnd();
}

// 为窗口的一半计算视口；修正模式只改变视口，裁剪窗口保持不变。
Viewport makeViewport(int panelX, int panelWidth)
{
    if (gViewMode == ViewMode::Original)
    {
        return {panelX, 0, panelWidth, gWindowHeight};
    }

    // 裁剪窗口的宽高均为 4，因此使用正方形视口使 x、y 缩放系数相等。
    // 正方形放在各自半区的中央，窗口缩放后仍保持图形比例。
    const int side = std::min(panelWidth, gWindowHeight);
    return {
        panelX + (panelWidth - side) / 2,
        (gWindowHeight - side) / 2,
        side,
        side,
    };
}

// 在指定视口中绘制一个三角形，每次重置矩阵，避免旋转状态相互影响。
void drawTriangleInViewport(const Viewport& viewport, bool rotated)
{
    glViewport(viewport.x, viewport.y, viewport.width, viewport.height);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    if (rotated)
    {
        glColor3f(1.0f, 0.0f, 0.0f);
        glRotatef(kRotationDegrees, 0.0f, 0.0f, 1.0f);
    }
    else
    {
        glColor3f(0.0f, 0.0f, 1.0f);
    }

    drawTriangle();
}

// 显示回调：左侧绘制蓝色三角形，右侧绘制逆时针旋转 90 度的红色三角形。
void display()
{
    glClear(GL_COLOR_BUFFER_BIT);

    // 窗口过窄时不绘制，避免产生宽度为零的半区。
    if (gWindowWidth < 2)
    {
        glFlush();
        return;
    }

    const int leftWidth = gWindowWidth / 2;
    const int rightWidth = gWindowWidth - leftWidth;

    drawTriangleInViewport(makeViewport(0, leftWidth), false);
    drawTriangleInViewport(makeViewport(leftWidth, rightWidth), true);

    glFlush();
}

// 窗口缩放回调：记录实际尺寸，始终保留题目给定的二维正交投影范围。
void reshape(int width, int height)
{
    gWindowWidth = std::max(width, 1);
    gWindowHeight = std::max(height, 1);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(kWindowLeft, kWindowRight, kWindowBottom, kWindowTop);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// 更新英文窗口标题，使截图能够区分原始效果和修正效果。
void updateWindowTitle()
{
    if (gViewMode == ViewMode::Original)
    {
        glutSetWindowTitle("Red and Blue Triangles - Original Viewports");
    }
    else
    {
        glutSetWindowTitle("Red and Blue Triangles - Corrected Viewports");
    }
}

// 键盘回调：按 1 显示原始视口，按 2 显示修正视口，按 Esc 退出。
void keyboard(unsigned char key, int, int)
{
    constexpr unsigned char kEscapeKey = 27;

    switch (key)
    {
    case '1':
        gViewMode = ViewMode::Original;
        break;
    case '2':
        gViewMode = ViewMode::Corrected;
        break;
    case kEscapeKey:
        std::exit(EXIT_SUCCESS);
    default:
        return;
    }

    updateWindowTitle();
    glutPostRedisplay();
}

// 初始化 OpenGL，使用与老师示例相同的白色背景。
void initializeOpenGL()
{
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
}

} // 匿名命名空间

int main(int argc, char* argv[])
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGB | GLUT_SINGLE);
    glutInitWindowSize(kInitialWindowWidth, kInitialWindowHeight);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Red and Blue Triangles - Original Viewports");

    initializeOpenGL();
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutMainLoop();

    return EXIT_SUCCESS;
}


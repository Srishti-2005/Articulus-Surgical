#include "Canvas.h"

#include <algorithm>
#include <cmath>

std::unique_ptr<Canvas> Canvas::_instance;

Canvas::Canvas()
    : _width(0)
    , _height(0)
{
}

Canvas::~Canvas()
{
}

void Canvas::onMouseMotion(int /*x*/, int /*y*/)
{
}

void Canvas::onResize(GLuint /*width*/, GLuint /*height*/)
{
}

void Canvas::clear()
{
    glClear(GL_COLOR_BUFFER_BIT);
}

void Canvas::swapBuffers()
{
    glutSwapBuffers();
}

void Canvas::drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue)
{
    cy = static_cast<GLint>(_height) - cy;
    glColor3ub(red, green, blue);
    glBegin(GL_POINTS);
    glVertex2f(static_cast<GLfloat>(cx) + 0.5f, static_cast<GLfloat>(cy) + 0.5f);
    glEnd();
}

void Canvas::drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue)
{
    drawCircleF(static_cast<GLfloat>(cx),
                static_cast<GLfloat>(cy),
                static_cast<GLfloat>(radius),
                red,
                green,
                blue,
                1.3f);
}

void Canvas::drawCircleF(GLfloat cx,
                         GLfloat cy,
                         GLfloat radius,
                         GLubyte red,
                         GLubyte green,
                         GLubyte blue,
                         GLfloat lineWidth)
{
    if (radius < 0.0f) {
        return;
    }

    static const int numSlices = 96;
    static const GLfloat twoPi = 2.0f * std::atan2(0.0f, -1.0f);
    static const GLfloat deltaAngle = twoPi / static_cast<GLfloat>(numSlices);

    const GLfloat glCenterY = static_cast<GLfloat>(_height) - cy;

    glPushAttrib(GL_LINE_BIT);
    glLineWidth(lineWidth);
    glColor3ub(red, green, blue);
    glBegin(GL_LINE_LOOP);
    GLfloat angle = 0.0f;
    for (int i = 0; i < numSlices; ++i, angle += deltaAngle) {
        glVertex2f(cx + 0.5f + radius * std::cos(angle),
                   glCenterY + 0.5f + radius * std::sin(angle));
    }
    glEnd();
    glPopAttrib();
}

void Canvas::drawEllipseF(GLfloat cx,
                          GLfloat cy,
                          GLfloat semiMajor,
                          GLfloat semiMinor,
                          GLfloat angleRad,
                          GLubyte red,
                          GLubyte green,
                          GLubyte blue,
                          GLfloat lineWidth)
{
    if (semiMajor <= 0.0f || semiMinor <= 0.0f) {
        return;
    }

    static const int numSlices = 120;
    static const GLfloat twoPi = 2.0f * std::atan2(0.0f, -1.0f);
    static const GLfloat deltaAngle = twoPi / static_cast<GLfloat>(numSlices);

    const GLfloat cosPhi = std::cos(angleRad);
    const GLfloat sinPhi = std::sin(angleRad);

    glPushAttrib(GL_LINE_BIT);
    glLineWidth(lineWidth);
    glColor3ub(red, green, blue);
    glBegin(GL_LINE_LOOP);
    GLfloat t = 0.0f;
    for (int i = 0; i < numSlices; ++i, t += deltaAngle) {
        const GLfloat localX = semiMajor * std::cos(t);
        const GLfloat localY = semiMinor * std::sin(t);
        // Rotate in top-left-origin canvas coordinates first, then flip Y to OpenGL space.
        const GLfloat canvasX = cx + localX * cosPhi - localY * sinPhi;
        const GLfloat canvasY = cy + localX * sinPhi + localY * cosPhi;
        glVertex2f(canvasX + 0.5f, static_cast<GLfloat>(_height) - canvasY + 0.5f);
    }
    glEnd();
    glPopAttrib();
}

void Canvas::drawText(GLint x, GLint y, const std::string& text, GLubyte red, GLubyte green, GLubyte blue)
{
    glColor3ub(red, green, blue);
    glRasterPos2i(x, static_cast<GLint>(_height) - y);
    for (char ch : text) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, static_cast<unsigned char>(ch));
    }
}

void Canvas::refresh()
{
    glutPostRedisplay();
}

void Canvas::reshape(GLuint width, GLuint height)
{
    _width = (std::max)(1u, width);
    _height = (std::max)(1u, height);
    glViewport(0, 0, _width, _height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, _width, 0, _height);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    onResize(_width, _height);
}

Canvas& Canvas::GetInstance()
{
    return *_instance.get();
}

void Canvas::SetInstance(Canvas* instance)
{
    _instance.reset(instance);
}

static void DisplayFunc()
{
    Canvas::GetInstance().display();
}

static void ReshapeFunc(int width, int height)
{
    Canvas::GetInstance().reshape(static_cast<GLuint>((std::max)(1, width)),
                                  static_cast<GLuint>((std::max)(1, height)));
}

static void MouseFunc(int button, int state, int x, int y)
{
    Canvas::GetInstance().onMouseButton(button, state, x, y);
}

static void MotionFunc(int x, int y)
{
    Canvas::GetInstance().onMouseMotion(x, y);
}

static void KeyboardFunc(unsigned char key, int x, int y)
{
    Canvas::GetInstance().onKeyboard(key, x, y);
}

void Canvas::create(GLuint width, GLuint height, const std::string& title)
{
    static const GLfloat pointSize = 9.0f;
    static const GLfloat lineWidth = 1.3f;
    static const GLfloat backColor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    _width = (std::max)(1u, width);
    _height = (std::max)(1u, height);
    glutInitWindowSize(static_cast<int>(_width), static_cast<int>(_height));
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE);
    glutCreateWindow(title.c_str());
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glClearColor(backColor[0], backColor[1], backColor[2], backColor[3]);
    glEnable(GL_POINT_SMOOTH);
    glPointSize(pointSize);
    glEnable(GL_LINE_SMOOTH);
    glLineWidth(lineWidth);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glutDisplayFunc(DisplayFunc);
    glutReshapeFunc(ReshapeFunc);
    glutKeyboardFunc(KeyboardFunc);
    glutMouseFunc(MouseFunc);
    glutMotionFunc(MotionFunc);
    Canvas::SetInstance(this);
}

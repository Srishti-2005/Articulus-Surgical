#ifndef Canvas_h
#define Canvas_h

#include <memory>
#include <string>
#include "glut.h"

//! Canvas represents a 2D window with built-in support for drawing points, circles,
//! ellipses, and status text, as well as receiving and processing window refresh,
//! window resize, mouse input, mouse motion, and keyboard input events.
//! The canvas coordinate system origin is located in the upper left hand corner with
//! the X axis pointing right and the Y axis pointing down.
class Canvas
{
public:
    //! Default destructor.
    virtual ~Canvas();
    //! Create a canvas of a specific initial size displaying the given text string in the title bar.
    //! \param width    Initial canvas width in pixels.
    //! \param height   Initial canvas height in pixels.
    //! \param title    Canvas title string.
    void create(GLuint width, GLuint height, const std::string& title);
    //! Receive window resize events.
    //! \param width    New window width in pixels.
    //! \param height   New window height in pixels.
    void reshape(GLuint width, GLuint height);
    //! Receive a window refresh event and redraw the entire canvas.
    virtual void display() = 0;
    //! Receive and process keyboard input events.
    //! \param key      Keyboard character.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onKeyboard(unsigned char key, int x, int y) = 0;
    //! Receive and process mouse button events.
    //! \param button   Which mouse button the event is generated for,
    //!                 one of GLUT_LEFT_BUTTON, GLUT_MIDDLE_BUTTON, or GLUT_RIGHT_BUTTON.
    //! \param state    Mouse button state, one of GLUT_UP or GLUT_DOWN.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onMouseButton(int button, int state, int x, int y) = 0;
    //! Receive and process active mouse motion events (while a mouse button is held).
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onMouseMotion(int x, int y);
    //! Optional hook invoked after the viewport is updated on window resize.
    virtual void onResize(GLuint width, GLuint height);
    //! Access the singleton canvas instance.
    static Canvas& GetInstance();

protected:
    //! Default constructor, protected for singleton object.
    Canvas();
    //! Disable copy constructor for singleton object.
    Canvas(const Canvas&) = delete;
    //! Disable assignment operator for singleton object.
    Canvas& operator=(const Canvas&) = delete;
    //! Trigger a window refresh event to redraw the canvas.
    void refresh();
    //! Clear the canvas to the background color.
    void clear();
    //! Show the canvas on the screen.
    void swapBuffers();
    //! Draw a point on the canvas at the specified location using the given RGB color.
    void drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw a circle on the canvas at the specified integer location and radius.
    void drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw a circle using floating-point center/radius and an explicit line width.
    void drawCircleF(GLfloat cx,
                     GLfloat cy,
                     GLfloat radius,
                     GLubyte red,
                     GLubyte green,
                     GLubyte blue,
                     GLfloat lineWidth);
    //! Draw a rotated ellipse using floating-point parameters and an explicit line width.
    void drawEllipseF(GLfloat cx,
                      GLfloat cy,
                      GLfloat semiMajor,
                      GLfloat semiMinor,
                      GLfloat angleRad,
                      GLubyte red,
                      GLubyte green,
                      GLubyte blue,
                      GLfloat lineWidth);
    //! Draw a single-line bitmap status string at canvas pixel coordinates (x, y).
    void drawText(GLint x, GLint y, const std::string& text, GLubyte red, GLubyte green, GLubyte blue);
    //! Set the singleton canvas instance.
    static void SetInstance(Canvas* instance);

protected:
    GLuint _width;
    GLuint _height;
    static std::unique_ptr<Canvas> _instance;
};

#endif // Canvas_h

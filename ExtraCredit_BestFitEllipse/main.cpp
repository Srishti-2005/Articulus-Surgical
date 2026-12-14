#include "MyCanvas.h"

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    Articulus::ExtraCreditCanvas* canvas = new Articulus::ExtraCreditCanvas();
    canvas->create(600, 600, "Articulus C++ Assignment - Extra Credit: Best-Fit Ellipse");
    glutMainLoop();
    return 0;
}

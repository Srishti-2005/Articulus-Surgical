#include "MyCanvas.h"

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    Articulus::Problem2Canvas* canvas = new Articulus::Problem2Canvas();
    canvas->create(600, 600, "Articulus C++ Assignment - Problem 2: Best-Fit Circle");
    glutMainLoop();
    return 0;
}

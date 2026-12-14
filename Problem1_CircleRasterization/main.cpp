#include "MyCanvas.h"

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    Articulus::Problem1Canvas* canvas = new Articulus::Problem1Canvas();
    canvas->create(600, 600, "Articulus C++ Assignment - Problem 1: Circle Rasterization");
    glutMainLoop();
    return 0;
}

#include "Model.h"
#include <cmath>
Model::Model(double a, double b, double h)
{ this->a = a;
this->b = b; 
this->h = h; 
}

Model::~Model() 
{

}
Model11::Model11(double a, double b)
    
   : Model(a, b, 0)
{

}
double Model11::calculate(double y, double u)
{ 
    return a * y + b * u; 
}
Model25::Model25(double a, double b) 
    : Model(a, b, 0)
{

}
double Model25::calculate(double y, double u)
{
    double sign = 0;
    if (u > 0)
        sign = 1;

    if (u < 0)
        sign = -1;

    return a * y + b * sign * (1 - exp(-abs(u)));
}
Model39::Model39(double b, double h)
    : Model(0, b, h)
{

}
double Model39::calculate(double y, double u) 
{
    return y + h * b * tanh(u);

}
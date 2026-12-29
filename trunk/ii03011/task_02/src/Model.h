#ifndef MODEL_H
#define MODEL_H
class Model {
protected: double a; double b; double h;
public: Model(double a, double b, double h);
   virtual double calculate(double y, double u) = 0;

   virtual ~Model();
};
class Model11 : public Model {
public: Model11(double a, double b);
   double calculate(double y, double u) override;
};
class Model25 : public Model {
public: Model25(double a, double b);
   double calculate(double y, double u) override;
};
class Model39 : public Model {
public: Model39(double b, double h);
   double calculate(double y, double u) override;
};
#endif
#include "raylib.h"
#include <fstream>
#include "sstream"
#include "string"
#include "vector"
#include "iostream"
#include "algorithm"
#include <math.h>

const int HEIGHT = 1000;
const int WIDTH = 1800;
const int MARGIN = 40;

struct f1Sample{
  double time;
  double x;     //this will act as the structure from data we get from the csv which has 5 parameters
  double y;     // time,x,y, speed and distance
  double speed;
  double distance;
};

std::vector<f1Sample> loadLap(const std::string& filename) {
  std::vector<f1Sample> samples;
  std::ifstream file(filename); // used to read the file
  if (!file.is_open()) {
    std::cerr << "Could not open " << filename << "\n";
    return samples;// error handling incase the file doesnt open
  }

  std::string line;
  std::getline(file,line);

  while (std::getline(file,line)) {
    std::stringstream ss(line);
    std::string field;
    f1Sample s;

    std::getline(ss, field, ','); s.time = std::stod(field);
    std::getline(ss, field, ','); s.x = std::stod(field);
    std::getline(ss, field, ','); s.y = std::stod(field);
    std::getline(ss, field, ','); s.speed = std::stod(field);
    std::getline(ss, field, ','); s.distance = std::stod(field);

    samples.push_back(s);
  }
  return samples;
  
}

struct Bounds{
  double minX;
  double maxX;
  double minY;
  double maxY;
};

Bounds FindBounds(std::vector<std::vector<double>>& lap) {
  Bounds b;
  b.minX = 1000000;
  b.maxX = -1000000;
  b.minY = 1000000;
  b.maxY = -1000000;

  for (const auto& k : lap) {
    if (k[0] < b.minX) {
      b.minX = k[0];
    }
    if (k[0] > b.maxX) {
      b.maxX = k[0];
    }
    if (k[1] < b.minY) {
      b.minY = k[1];
    }
    if (k[1] > b.maxY) {
      b.maxY = k[1];
    } 
  }
  return b;
}

double DegreesToRadians(double NumInDegrees) {
  const double pi = 3.14159265358979323846;
  double NumInRadians = (pi/180)*NumInDegrees;
  return NumInRadians;
}

double FindScale(Bounds b) {
  double RangeX = b.maxX - b.minX;
  double RangeY = b.maxY - b.minY;

  double ScaleX = (WIDTH - 2*MARGIN)/RangeX;//1720 and 920 were chosen as this seems like a decent amount of margin that can be given to the window
  double ScaleY = (HEIGHT - 2*MARGIN)/RangeY;

  double MinimumAxisValue = std:: min(ScaleX,ScaleY);
  return MinimumAxisValue;
}

std::vector<std::vector<double>> RotateTrack(const std::vector<f1Sample>& lap) {
  double NewXValue;
  double NewYValue;
  double CurrentMinimumScale = 0;
  Bounds CurrentBounds;
  double MinimumScaleFound;
  std::vector<std::vector<double>> FinalRotatedLap;
  // std::vector<std::vector<double>> RotatedLap;
  for (int i=0; i<360;i++) {
    std::vector<std::vector<double>> RotatedLap;
    for (const auto& r : lap) {
      NewXValue = (r.x)*cos(DegreesToRadians(i)) - (r.y)*sin(DegreesToRadians(i));
      NewYValue = (r.x)*sin(DegreesToRadians(i)) + (r.y)*cos(DegreesToRadians(i));
      RotatedLap.push_back({NewXValue,NewYValue,r.time,r.distance,r.speed});// rotated the values based off each degree in the loop
    }
    CurrentBounds = FindBounds(RotatedLap);// is entered into bounds to find the min and max of x and y values
    MinimumScaleFound = FindScale(CurrentBounds);
    if (MinimumScaleFound >= CurrentMinimumScale) {
      CurrentMinimumScale = MinimumScaleFound;
      FinalRotatedLap = RotatedLap;
    }
  }
  return FinalRotatedLap;
}

std::vector<std::vector<double>> LapsToPixels(Bounds b, std::vector<std::vector<double>>& lap) {//edit start
  Bounds bounds = FindBounds(lap);
  double MinimumAxisValue = FindScale(bounds);

  double PixelX;
  double PixelY;
  std::vector<std::vector<double>> pixels;

  for (const auto& j : lap) {
    PixelX = 40 + (j[0] - b.minX)*MinimumAxisValue;
    PixelY = HEIGHT - MARGIN -  (j[1] - b.minY)*MinimumAxisValue;
    pixels.push_back({PixelX,PixelY,j[2],j[3],j[4]});
  }
  return pixels;
}

Vector2 CarPositioningLinear(double CurrentTime, std::vector<std::vector<double>>& lap) {
  bool CoordinatesFound = false;
  for (int TimeDetective = 0; TimeDetective<lap.size()-1; TimeDetective++) {
    if (lap[TimeDetective][2] < CurrentTime and CurrentTime < lap[TimeDetective+1][2]) {
      double Time1 = lap[TimeDetective][2];
      double Time2 = lap[TimeDetective+1][2];
      double x1 = lap[TimeDetective][0];
      double x2 = lap[TimeDetective+1][0];
      double CurrentX = x1 + (CurrentTime - Time1)*((x2-x1)/(Time2-Time1));

      double y1 = lap[TimeDetective][1];
      double y2 = lap[TimeDetective+1][1];
      double CurrentY = y1 + (CurrentTime - Time1)*((y2-y1)/(Time2-Time1));
      CoordinatesFound = true;
      return {(float)CurrentX,(float)CurrentY};
    }
    else if (lap[TimeDetective][2] == CurrentTime) {
      CoordinatesFound = true;
      return {(float)lap[TimeDetective][0],(float)lap[TimeDetective][1]};
    }
  }
  if (!CoordinatesFound) {
      return {(float)lap.back()[0],(float)lap.back()[1]};
    }
}
//start of cubic hermite spline

double CubicHermiteSplineInterpolation(double h, double Numbers[4], double dt) {
  double Pt1 = (2*pow(h,3) - 3*pow(h,2) + 1)*Numbers[0];
  double Pt2 = (pow(h,3) - 2*pow(h,2) + h)*Numbers[1]*dt;
  double Pt3 = (-2*pow(h,3) + 3*pow(h,2))*Numbers[2];
  double Pt4 = (pow(h,3) - pow(h,2))*Numbers[3]*dt;
  return Pt1 + Pt2 + Pt3 + Pt4;
}

Vector2 CarPositioning(double CurrentTime, std::vector<std::vector<double>>& lap) {
  for (int TimeDetective = 0; TimeDetective<lap.size(); TimeDetective++) {
    if (lap[TimeDetective][2] <= CurrentTime and CurrentTime < lap[TimeDetective+1][2]) {
      double Time1 = lap[TimeDetective][2];
      double Time2 = lap[TimeDetective+1][2];

      double x1 = lap[TimeDetective][0];
      double x2 = lap[TimeDetective+1][0];

      double y1 = lap[TimeDetective][1];
      double y2 = lap[TimeDetective+1][1];

      double TimePrev;
      double TimeNext;
      double xPrev;
      double xNext;
      double yPrev;
      double yNext;
      if (TimeDetective == 0){
        TimePrev = Time1;
        TimeNext = lap[TimeDetective+2][2];
        xPrev = x1;
        xNext = lap[TimeDetective+2][0];
        yPrev = y1;
        yNext = lap[TimeDetective+2][1];
      }
      else if (TimeDetective == lap.size()-1) {
        TimeNext = Time2;
        TimePrev = lap[TimeDetective-1][2];
        xNext = x2;
        xPrev = lap[TimeDetective-1][0];
        yNext = y2;
        yPrev = lap[TimeDetective-1][1];
      }
      else {
        TimePrev = lap[TimeDetective-1][2];
        TimeNext = lap[TimeDetective+2][2];
        xPrev = lap[TimeDetective-1][0];
        xNext = lap[TimeDetective+2][0];
        yPrev = lap[TimeDetective-1][1];
        yNext = lap[TimeDetective+2][1];
      }
    
      double m0X = (x2 - xPrev)/(Time2 - TimePrev);
      double m1X = (xNext - x1)/(TimeNext - Time1);
      double m0Y = (y2 - yPrev)/(Time2 - TimePrev);
      double m1Y = (yNext - y1)/(TimeNext - Time1);

      double NumbersX[4] = {x1,m0X,x2,m1X};
      double NumbersY[4] = {y1,m0Y,y2,m1Y};
      double TimeH = (CurrentTime - Time1)/(Time2 - Time1);

      double CurrentX = CubicHermiteSplineInterpolation(TimeH,NumbersX,(Time2-Time1));
      double CurrentY = CubicHermiteSplineInterpolation(TimeH,NumbersY,(Time2-Time1));      
      return {(float)CurrentX,(float)CurrentY};
    }
    }//return point 
    return {(float)lap.back()[0], (float)lap.back()[1]};
  }

int main() {
  auto pia = loadLap("PIA.csv");
  auto RotatedPia = RotateTrack(pia);
  auto boundsPIA = FindBounds(RotatedPia);
  std::vector<std::vector<double>> PixelsReceivedPIA = LapsToPixels(boundsPIA, RotatedPia);

  auto ver = loadLap("VER.csv");
  auto RotatedVer = RotateTrack(ver);
  auto boundsVer = FindBounds(RotatedVer);
  std::vector<std::vector<double>> PixelsReceivedVER = LapsToPixels(boundsVer, RotatedVer);

  Vector2 pos = CarPositioning(0,PixelsReceivedPIA);
  printf("Position: (%.2f, %.2f)\n", pos.x, pos.y);

  SetConfigFlags(FLAG_VSYNC_HINT);
  InitWindow(WIDTH, HEIGHT, "F1 Telemetry Comparer");
  SetTargetFPS(120);

  double t = 0.0;
  while (!WindowShouldClose()) {
    BeginDrawing();
    ClearBackground(BLACK);
    t += GetFrameTime();

    for (const auto& point : PixelsReceivedPIA) {
      DrawCircleV(
        Vector2{ (float)point[0], (float)point[1]},
        3.0f,
        GRAY
      );
      }

      for (const auto& point : PixelsReceivedVER) {
      DrawCircleV(
        Vector2{ (float)point[0], (float)point[1]},
        3.0f,
        GRAY
      );
      }

      DrawCircleV(
        CarPositioning(t,PixelsReceivedPIA),
        10.0f,
        ORANGE
      );

      DrawCircleV(
        CarPositioning(t,PixelsReceivedVER),
        10.0f,
        BLUE
      );

    DrawFPS(10,10);
    EndDrawing();
    }
    CloseWindow();
    return 0;
  }
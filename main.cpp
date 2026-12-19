#include "raylib.h"
#include <fstream>
#include "sstream"
#include "string"
#include "vector"
#include "iostream"
#include "algorithm"
#include <math.h>
#include <list>
#include <cmath>
#include <iterator>

const int HEIGHT = 1000;
const int WIDTH = 1800;
const int MARGIN = 40;

int RotationAngle = 0;

// struct Vector2 {
//   double x;
//   double y;
// };

struct f1Sample{
  double time;
  double x;     //this will act as the structure from data we get from the csv which has 5 parameters
  double y;     // time,x,y, speed and distance
  double speed;
  double distance;
};

struct DriverLap{
  std::vector<double> time;
  std::vector<double> distance;
  std::vector<double> pathdistance;
  std::vector<std::vector<double>> position;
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
  if (RotationAngle == 0) {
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
        RotationAngle = i;
      }
    }
  }
  else {
    for (const auto& r : lap) {
        NewXValue = (r.x)*cos(DegreesToRadians(RotationAngle)) - (r.y)*sin(DegreesToRadians(RotationAngle));
        NewYValue = (r.x)*sin(DegreesToRadians(RotationAngle)) + (r.y)*cos(DegreesToRadians(RotationAngle));
        FinalRotatedLap.push_back({NewXValue,NewYValue,r.time,r.distance,r.speed});// rotated the values based off each degree in the loop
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

DriverLap MovingSmoothly(const std::vector<std::vector<double>>& lap) {//edit start
  std::vector<double> TimeList;
  std::vector<double> DistanceList;
  std::vector<double> PathDistanceList;
  std::vector<double> PathDistanceList_InMetres;
  std::vector<std::vector<double>> pixels;
  double xPrev = lap[0][0];
  double yPrev = lap[0][1];
  double SumOfPathDistance = 0;

  for (const auto& ms : lap) {
    TimeList.push_back(ms[2]);
    DistanceList.push_back(ms[3]);

    double ArcDistance = std::hypot((ms[0] - xPrev),(ms[1] - yPrev));
    PathDistanceList.push_back(ArcDistance + SumOfPathDistance);
    SumOfPathDistance += ArcDistance;
    xPrev = ms[0];
    yPrev = ms[1];
    pixels.push_back({ms[0],ms[1]});

  }

  double PathScaleFactor = DistanceList.back()/PathDistanceList.back();
  for (const auto& OldDistance : PathDistanceList) {
    double CorrectedDistance = (PathScaleFactor)*OldDistance;
    PathDistanceList_InMetres.push_back(CorrectedDistance);
  }
  DriverLap DL;
  DL.time = TimeList;
  DL.distance = DistanceList;
  DL.pathdistance = PathDistanceList_InMetres;
  DL.position = pixels;
  return DL;
}

struct PosInLapVariables {
  int index;
  double fraction;
};

PosInLapVariables PosInLap(double value, const std::vector<double>&ChosenList) {
  PosInLapVariables p;

  if (value < ChosenList.front()) {
      p.index = 0;
      p.fraction = 0;
      return p;
    }
    else if (value > ChosenList.back()) {
      p.index = ChosenList.size() - 2;
      p.fraction = 1;
      return p;
    }

  for (int index = 0; index<ChosenList.size()-1; index++) {

    if (ChosenList[index] <= value && value <= ChosenList[index+1]) {
      p.index = index;
      p.fraction = ((value-ChosenList[index])/(ChosenList[index+1] - ChosenList[index]));
    }
  }
  return p;

  }//return point posinlap

  Vector2 DriverPosOnTrack(double t, const DriverLap& lap) {
    PosInLapVariables pv1;
    pv1 = PosInLap(t,lap.time);
    double d = lap.distance[(pv1.index)] + pv1.fraction*(lap.distance[(pv1.index+1)]-lap.distance[(pv1.index)]);

    PosInLapVariables pv2;
    pv2 = PosInLap(d,lap.pathdistance);
    double positionX = lap.position[pv2.index][0] + pv2.fraction*(lap.position[pv2.index + 1][0] - lap.position[pv2.index][0]);
    double positionY = lap.position[pv2.index][1] + pv2.fraction*(lap.position[pv2.index + 1][1] - lap.position[pv2.index][1]);
    
    return {(float)positionX,(float)positionY};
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

  auto PIAlap = MovingSmoothly(PixelsReceivedPIA);
  auto VERlap = MovingSmoothly(PixelsReceivedVER);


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
        //CarPositioning(t,PixelsReceivedPIA),
        DriverPosOnTrack(t,PIAlap),
        10.0f,
        ORANGE
      );

      DrawCircleV(
        //CarPositioning(t,PixelsReceivedVER),
        DriverPosOnTrack(t,VERlap),
        10.0f,
        BLUE
      );

    DrawFPS(10,10);
    EndDrawing();
    }
    CloseWindow();
    return 0;
  }//come back here if fails
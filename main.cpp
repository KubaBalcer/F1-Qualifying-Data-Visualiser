#include "raylib.h"
#include <fstream>
#include "sstream"
#include "string"
#include "vector"
#include "iostream"
#include "algorithm"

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

Bounds FindBounds(const std::vector<f1Sample>& lap) {
  Bounds b;
  b.minX = 1000000;
  b.maxX = -1000000;
  b.minY = 1000000;
  b.maxY = -1000000;

  for (const auto& k : lap) {
    if (k.x < b.minX) {
      b.minX = k.x;
    }
    if (k.x > b.maxX) {
      b.maxX = k.x;
    }
    if (k.y < b.minY) {
      b.minY = k.y;
    }
    if (k.y > b.maxY) {
      b.maxY = k.y;
    } 
  }
  return b;
}

std::vector<std::vector<double>> LapsToPixels(Bounds b, const std::vector<f1Sample>& lap) {
  double RangeX = b.maxX - b.minX;
  double RangeY = b.maxY - b.minY;

  double ScaleX = (WIDTH - 2*MARGIN)/RangeX;//1720 and 920 were chosen as this seems like a decent amount of margin that can be given to the window
  double ScaleY = (HEIGHT - 2*MARGIN)/RangeY;

  double PixelX;
  double PixelY;

  double MinimumAxisValue = std:: min(ScaleX,ScaleY);
  std::vector<std::vector<double>> pixels;

  for (const auto& j : lap) {
    PixelX = 40 + (j.x - b.minX)*MinimumAxisValue;
    PixelY = HEIGHT - (j.y - b.minY)*MinimumAxisValue;
    pixels.push_back({PixelX,PixelY});
  }
  return pixels;
}

int main() {
  auto pia = loadLap("PIA.csv");
  auto bounds = FindBounds(pia);
  std::cout << bounds.minX << " " << bounds.maxX << " "
          << bounds.minY << " " << bounds.maxY << "\n";
  std::vector<std::vector<double>> PixelsReceived = LapsToPixels(bounds, pia);

  InitWindow(WIDTH, HEIGHT, "F1 Telemetry Comparer");
  SetTargetFPS(60);

  while (!WindowShouldClose()) {
    BeginDrawing();
    ClearBackground(BLACK);

    for (const auto& point : PixelsReceived) {
      DrawCircleV(
        Vector2{ (float)point[0], (float)point[1]},
        10.0f,
        ORANGE
      );
      }
    EndDrawing();
    }
    CloseWindow();
    return 0;
  }
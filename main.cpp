#include <iostream>
#include <string>

#include "app/recommendation_app.h"
#include "task_scheduler_detail.h"

void ParseArgs(int argc, char *argv[], bool &console_mode, AppConfig &config,
               AppRequest &request) {
  for (int i = 1; i < argc; i++) {
    std::string arg = argv[i];
    if (arg == "--console") {
      console_mode = true;
    } else if (arg == "--lat" && i + 1 < argc) {
      request.lat = std::stod(argv[++i]);
    } else if (arg == "--lon" && i + 1 < argc) {
      request.lon = std::stod(argv[++i]);
    } else if (arg == "--city" && i + 1 < argc) {
      request.city = argv[++i];
    } else if (arg == "--radius" && i + 1 < argc) {
      config.search_radius_m = std::stod(argv[++i]);
    } else if (arg == "--description") {
      config.with_description = true;
    }
  }
}

int main(int argc, char *argv[]) {
  bool console_mode = false;
  AppConfig config = RecommendationApp::ReadConfig();
  AppRequest request;

  ParseArgs(argc, argv, console_mode, config, request);

  RecommendationApp app(config);

  try {
    if (console_mode) {
      std::cout << RecommendationApp::FormatConsoleReport(
          app.BuildRecommendations(request));
    } else {
      std::cout << app.BuildRecommendationsJson(request) << std::endl;
    }
  } catch (const TTaskSchedulerException &e) {
    std::cerr << "Ошибка: " << e.what() << "\n";
    return 1;
  }

  return 0;
}
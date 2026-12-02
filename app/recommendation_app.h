#pragma once
#include <string>
#include <vector>

struct AppRequest {
  double lat = 0.0;
  double lon = 0.0;
  std::string city;
};

struct Location {
  double lat = 0.0;
  double lon = 0.0;
  std::string city;
  std::string full_name;
};

struct Weather {
  double temp_c = 0.0;
  double feels_like_c = 0.0;
  double wind_kmph = 0.0;
  double precip_mm = 0.0;
  std::string desc;
  std::string icon;
};

struct Place {
  std::string name;
  std::string address;
  std::string category;
  std::string description;
  int distance_m = 0;
};

struct AppResponse {
  Location location;
  Weather weather;
  std::vector<Place> places;
  bool bad_weather = false;
};

struct AppConfig {
  long timeout_ms = 5000;
  double search_radius_m = 2500.0;
  std::string gigachat_key;
  bool with_description = false;
  std::string cache_dir = "./cache";
  int cache_ttl_seconds = 20 * 60;
};

class RecommendationApp {
 public:
  explicit RecommendationApp(AppConfig config);

  static AppConfig ReadConfig();

  AppResponse BuildRecommendations(const AppRequest &request) const;

  std::string BuildRecommendationsJson(const AppRequest &request) const;

  static std::string FormatConsoleReport(const AppResponse &response);

  static std::string ResponseToJson(const AppResponse &response);

 private:
  AppConfig config_;
};
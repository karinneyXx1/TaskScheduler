#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include <string>

#include "recommendation_app.h"

inline std::string MakeCacheKey(const AppRequest &request,
                                const AppConfig &config) {
  return request.city + "_" + std::to_string((int)(request.lat * 1000)) + "_" +
         std::to_string((int)(request.lon * 1000)) + "_" +
         (config.with_description ? "desc" : "nodesc");
}

inline bool IsCacheValid(const std::string &cache_file, int ttl_seconds) {
  if (!std::filesystem::exists(cache_file)) {
    return false;
  }
  auto last_write = std::filesystem::last_write_time(cache_file);
  auto age = std::filesystem::file_time_type::clock::now() - last_write;
  auto age_seconds =
      std::chrono::duration_cast<std::chrono::seconds>(age).count();
  return age_seconds < ttl_seconds;
}

inline AppResponse ReadCache(const std::string &cache_file) {
  std::ifstream file(cache_file);
  std::string content((std::istreambuf_iterator<char>(file)),
                      std::istreambuf_iterator<char>());
  auto j = nlohmann::json::parse(content);

  AppResponse response;
  response.location.city = j["location"]["city"].get<std::string>();
  response.location.full_name =
      j["location"]["display_name"].get<std::string>();
  response.location.lat = j["location"]["lat"].get<double>();
  response.location.lon = j["location"]["lon"].get<double>();

  response.weather.temp_c = j["weather"]["temp"].get<double>();
  response.weather.desc = j["weather"]["desc"].get<std::string>();
  response.weather.icon = j["weather"]["icon"].get<std::string>();
  response.weather.wind_kmph = j["weather"]["wind"].get<double>();
  response.weather.precip_mm = j["weather"]["precip"].get<double>();

  response.bad_weather = j["bad_weather"].get<bool>();

  for (auto &item : j["places"]) {
    Place p;
    p.name = item["name"].get<std::string>();
    p.address = item["address"].get<std::string>();
    p.category = item["category"].get<std::string>();
    p.description = item["description"].get<std::string>();
    p.distance_m = item["distance"].get<int>();
    response.places.push_back(p);
  }

  return response;
}

inline void WriteCache(const std::string &cache_file,
                       const AppResponse &response) {
  std::filesystem::create_directories(
      std::filesystem::path(cache_file).parent_path());

  nlohmann::json j;
  j["location"]["city"] = response.location.city;
  j["location"]["display_name"] = response.location.full_name;
  j["location"]["lat"] = response.location.lat;
  j["location"]["lon"] = response.location.lon;
  j["weather"]["temp"] = response.weather.temp_c;
  j["weather"]["desc"] = response.weather.desc;
  j["weather"]["icon"] = response.weather.icon;
  j["weather"]["wind"] = response.weather.wind_kmph;
  j["weather"]["precip"] = response.weather.precip_mm;
  j["bad_weather"] = response.bad_weather;

  for (auto &p : response.places) {
    nlohmann::json item;
    item["name"] = p.name;
    item["address"] = p.address;
    item["category"] = p.category;
    item["description"] = p.description;
    item["distance"] = p.distance_m;
    j["places"].push_back(item);
  }

  std::ofstream file(cache_file);
  file << j.dump(2);
}
#include "recommendation_app.h"

#include <cpr/cpr.h>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

#include "../lib/task_scheduler.h"
#include "cache.h"

using json = nlohmann::json;
using task_scheduler_detail::Move;

RecommendationApp::RecommendationApp(AppConfig config) : config_(config) {}

AppConfig RecommendationApp::ReadConfig() {
  AppConfig config;
  const char *gigachat_key = std::getenv("GIGACHAT_KEY");
  if (gigachat_key && gigachat_key[0] != '\0') {
    config.gigachat_key = gigachat_key;
    return config;
  }

  std::ifstream env_file(".env");
  if (!env_file.is_open()) {
    env_file.open("../.env");
  }

  if (env_file.is_open()) {
    std::string line;
    while (std::getline(env_file, line)) {
      size_t pos = line.find('=');
      if (pos == std::string::npos) {
        continue;
      }

      std::string name = line.substr(0, pos);
      if (name != "GIGACHAT_KEY") {
        continue;
      }

      std::string value = line.substr(pos + 1);
      value.erase(0, value.find_first_not_of(" \t\r\n"));
      value.erase(value.find_last_not_of(" \t\r\n") + 1);

      if (!value.empty()) {
        config.gigachat_key = value;
      }
    }
  }

  std::filesystem::path exe_path =
      std::filesystem::read_symlink("/proc/self/exe");
  config.cache_dir = exe_path.parent_path() / "cache";

  return config;
}

static Location GeocodeCity(const std::string &city, long timeout_ms) {
  cpr::Response response = cpr::Get(
      cpr::Url{"https://nominatim.openstreetmap.org/search"},
      cpr::Parameters{{"city", city}, {"format", "json"}, {"limit", "1"}},
      cpr::Header{{"User-Agent", "recommendation_app"}},
      cpr::Timeout{static_cast<int>(timeout_ms)});

  if (response.status_code != 200) {
    throw TTaskSchedulerException("Не удалось геокодировать город");
  }

  auto j = json::parse(response.text);
  if (j.empty()) {
    throw TTaskSchedulerException("Город не найден");
  }
  double lat = std::stod(j[0]["lat"].get<std::string>());
  double lon = std::stod(j[0]["lon"].get<std::string>());
  std::string display_name = j[0]["display_name"].get<std::string>();
  return Location{lat, lon, city, display_name};
}

static Location GetLocationByIp(long timeout_ms) {
  cpr::Response response = cpr::Get(cpr::Url{"http://ip-api.com/json"},
                                    cpr::Timeout{static_cast<int>(timeout_ms)});

  if (response.status_code != 200) {
    throw TTaskSchedulerException("Не удалось определить местоположение по IP");
  }

  try {
    auto j = json::parse(response.text);
    return Location{j["lat"].get<double>(), j["lon"].get<double>(),
                    j["city"].get<std::string>(), j["city"].get<std::string>()};
  } catch (...) {
    throw TTaskSchedulerException("Ошибка парсинга ответа ip-api.com");
  }
}

static Location GetLocation(const AppRequest &request, long timeout_ms) {
  if (request.lat != 0.0 && request.lon != 0.0) {
    std::string city =
        request.city.empty()
            ? std::to_string(request.lat) + "," + std::to_string(request.lon)
            : request.city;
    return Location{request.lat, request.lon, city, city};
  }

  if (!request.city.empty()) {
    Location loc = GeocodeCity(request.city, timeout_ms);
    return loc;
  }

  return GetLocationByIp(timeout_ms);
}

static Weather GetWeather(const Location &loc, long timeout_ms) {
  cpr::Response response =
      cpr::Get(cpr::Url{"https://wttr.in/" + loc.city + "?format=j1"},
               cpr::Timeout{static_cast<int>(timeout_ms)});

  if (response.status_code != 200) {
    throw TTaskSchedulerException("Не удалось получить погоду");
  }

  try {
    auto j = json::parse(response.text);
    auto current = j["current_condition"][0];
    return Weather{std::stod(current["temp_C"].get<std::string>()),
                   0.0,
                   std::stod(current["windspeedKmph"].get<std::string>()),
                   std::stod(current["precipMM"].get<std::string>()),
                   current["weatherDesc"][0]["value"].get<std::string>(),
                   ""};
  } catch (...) {
    throw TTaskSchedulerException("Ошибка парсинга погоды");
  }
}

static std::string GetGigaChatToken(const std::string &auth_key,
                                    long timeout_ms) {
  cpr::Response response = cpr::Post(
      cpr::Url{"https://ngw.devices.sberbank.ru:9443/api/v2/oauth"},
      cpr::Header{{"Authorization", "Basic " + auth_key},
                  {"RqUID", "123e4567-e89b-12d3-a456-426614174000"},
                  {"Content-Type", "application/x-www-form-urlencoded"}},
      cpr::Body{"scope=GIGACHAT_API_PERS"},
      cpr::Timeout{static_cast<int>(timeout_ms)});

  if (response.status_code != 200) {
    throw TTaskSchedulerException("Не удалось получить токен GigaChat");
  }

  try {
    auto j = json::parse(response.text);
    return j["access_token"].get<std::string>();
  } catch (...) {
    throw TTaskSchedulerException("Ошибка парсинга токена GigaChat");
  }
}

static std::string GetPlaceDescription(const std::string &place_name,
                                       const std::string &token,
                                       long timeout_ms) {
  json body;
  body["model"] = "GigaChat";
  body["messages"] = json::array(
      {{{"role", "user"},
        {"content", "Опиши кратко место '" + place_name +
                        "' для туриста в 1-2 предложениях на русском языке. "
                        "Пиши сразу начиная с тире и не "
                        "повторяй название места в описании."}}});
  body["max_tokens"] = 100;

  cpr::Response response = cpr::Post(
      cpr::Url{"https://gigachat.devices.sberbank.ru/api/v1/chat/completions"},
      cpr::Header{{"Authorization", "Bearer " + token},
                  {"Content-Type", "application/json"}},
      cpr::Body{body.dump()}, cpr::Timeout{static_cast<int>(timeout_ms)});

  if (response.status_code != 200) {
    return "";
  }

  try {
    auto j = json::parse(response.text);
    return j["choices"][0]["message"]["content"].get<std::string>();
  } catch (...) {
    return "";
  }
}

static std::vector<Place> GetPlaces(const Location &loc, const Weather &weather,
                                    const AppConfig &config) {
  bool bad_weather = weather.precip_mm > 1.0 || weather.wind_kmph > 40;

  std::vector<std::pair<std::string, std::string>> categories =
      bad_weather
          ? std::vector<std::pair<std::string, std::string>>{{"amenity",
                                                              "museum"},
                                                             {"amenity",
                                                              "restaurant"},
                                                             {"amenity",
                                                              "cafe"},
                                                             {"amenity",
                                                              "cinema"}}
          : std::vector<std::pair<std::string, std::string>>{
                {"leisure", "park"},
                {"tourism", "viewpoint"},
                {"tourism", "attraction"},
                {"amenity", "museum"},
                {"amenity", "restaurant"}};

  std::vector<Place> places;
  std::string coords = std::to_string(loc.lat) + "," + std::to_string(loc.lon);

  for (auto &[key, value] : categories) {
    std::string query = "[out:json];node(around:" +
                        std::to_string((int)config.search_radius_m) + "," +
                        coords + ")[\"" + key + "\"=\"" + value +
                        "\"];out body;";

    cpr::Response response =
        cpr::Get(cpr::Url{"https://overpass-api.de/api/interpreter"},
                 cpr::Parameters{{"data", query}},
                 cpr::Timeout{static_cast<int>(config.timeout_ms)});

    if (response.status_code != 200) {
      continue;
    }

    try {
      auto j = json::parse(response.text);
      for (auto &element : j["elements"]) {
        Place p;
        if (element["tags"].contains("name:ru")) {
          p.name = element["tags"]["name:ru"].get<std::string>();
        } else if (element["tags"].contains("name")) {
          p.name = element["tags"]["name"].get<std::string>();
        } else {
          continue;
        }

        if (element["tags"].contains("addr:street")) {
          p.address = element["tags"]["addr:street"].get<std::string>();
          if (element["tags"].contains("addr:housenumber")) {
            p.address +=
                ", " + element["tags"]["addr:housenumber"].get<std::string>();
          }
        }

        p.category = value;

        double place_lat = element["lat"].get<double>();
        double place_lon = element["lon"].get<double>();
        double diff_lat_km = (place_lat - loc.lat) * 111.0;
        double diff_lon_km =
            (place_lon - loc.lon) * 111.0 * std::cos(loc.lat * 3.14159 / 180.0);
        p.distance_m = (int)(std::sqrt(diff_lat_km * diff_lat_km +
                                       diff_lon_km * diff_lon_km) *
                             1000);
        places.push_back(p);
      }
    } catch (...) {
      continue;
    }
  }

  if (places.empty()) {
    throw TTaskSchedulerException("Не удалось найти места рядом");
  }

  if (!config.gigachat_key.empty() && config.with_description) {
    try {
      std::string token =
          GetGigaChatToken(config.gigachat_key, config.timeout_ms);
      int count = 0;
      for (auto &p : places) {
        if (count++ >= 5) {
          break;
        }
        p.description = GetPlaceDescription(p.name, token, config.timeout_ms);
      }
    } catch (const TTaskSchedulerException &e) {
      std::cerr << "GigaChat error: " << e.what() << std::endl;
    } catch (const std::exception &e) {
      std::cerr << "GigaChat std exception: " << e.what() << std::endl;
    }
  }

  return places;
}

AppResponse RecommendationApp::BuildRecommendations(
    const AppRequest &request) const {
  std::string cache_key = MakeCacheKey(request, config_);
  std::string cache_file = config_.cache_dir + "/" + cache_key + ".json";

  if (IsCacheValid(cache_file, config_.cache_ttl_seconds)) {
    return ReadCache(cache_file);
  }

  TTaskScheduler scheduler;

  auto loc_task = scheduler.Add(
      [&request, this]() { return GetLocation(request, config_.timeout_ms); });

  auto loc_future_for_w = loc_task.GetFutureResult<const Location &>();
  auto loc_future_for_p = loc_task.GetFutureResult<const Location &>();
  auto loc_future_for_res = loc_task.GetFutureResult<const Location &>();

  auto weather_task = scheduler.Add(
      [this](const Location &loc) {
        return GetWeather(loc, config_.timeout_ms);
      },
      Move(loc_future_for_w));

  auto weather_future_for_p = weather_task.GetFutureResult<const Weather &>();
  auto weather_future_for_res = weather_task.GetFutureResult<const Weather &>();

  auto places_task = scheduler.Add(
      [this](Location loc, Weather weather) {
        return GetPlaces(loc, weather, config_);
      },
      Move(loc_future_for_p), Move(weather_future_for_p));

  auto places_future = places_task.GetFutureResult<std::vector<Place>>();

  scheduler.ExecuteAll();

  AppResponse response;
  response.location = loc_future_for_res.Get();
  response.weather = weather_future_for_res.Get();
  response.places = places_future.Get();
  response.bad_weather =
      response.weather.precip_mm > 1.0 || response.weather.wind_kmph > 40;

  WriteCache(cache_file, response);

  return response;
}

std::string RecommendationApp::ResponseToJson(const AppResponse &response) {
  json result;

  result["weather"]["temp"] = response.weather.temp_c;
  result["weather"]["desc"] = response.weather.desc;
  result["weather"]["icon"] = response.bad_weather ? "🌧️" : "☀️";
  result["weather"]["wind"] = response.weather.wind_kmph;
  result["weather"]["precip"] = response.weather.precip_mm;

  result["places"] = json::array();
  for (auto &place : response.places) {
    json item;
    item["name"] = place.name;
    item["address"] = place.address;
    item["category"] = place.category;
    item["distance"] = place.distance_m;
    item["description"] = place.description;
    result["places"].push_back(item);
  }
  result["location"]["city"] = response.location.city;
  result["location"]["display_name"] = response.location.full_name;

  return result.dump();
}

std::string RecommendationApp::BuildRecommendationsJson(
    const AppRequest &request) const {
  AppResponse response = BuildRecommendations(request);
  return ResponseToJson(response);
}

std::string RecommendationApp::FormatConsoleReport(
    const AppResponse &response) {
  std::string out;

  out += "\n--- Погода ---\n";
  out += response.weather.desc + ", " +
         std::to_string((int)response.weather.temp_c) + "°C\n";
  out += "Осадки: " + std::to_string(response.weather.precip_mm) + " мм, " +
         "Ветер: " + std::to_string(response.weather.wind_kmph) + " км/ч\n";

  out += "\n--- Рекомендуемые места ---\n";
  int count = 0;
  for (auto &p : response.places) {
    if (count >= 5) {
      break;
    }
    out += std::to_string(++count) + ". " + p.name;
    if (!p.address.empty()) {
      out += " - " + p.address;
    }
    if (!p.description.empty()) {
      out += "   " + p.description;
    }
    out += " (" + std::to_string(p.distance_m) + " м)\n";
  }

  return out;
}

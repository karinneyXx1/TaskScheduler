#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include <string>

#include "../app/cache.h"
#include "../app/recommendation_app.h"
#include "task_scheduler.h"

using json = nlohmann::json;

namespace {

AppResponse MakeSampleResponse() {
  AppResponse response;
  response.location.city = "Москва";
  response.location.full_name = "Москва, Центральный федеральный округ, Россия";
  response.location.lat = 55.7505;
  response.location.lon = 37.6174;
  response.weather.temp_c = 10.0;
  response.weather.desc = "Partly cloudy";
  response.weather.icon = "☀️";
  response.weather.wind_kmph = 15.0;
  response.weather.precip_mm = 0.0;
  response.bad_weather = false;
  Place p1;
  p1.name = "Красная площадь";
  p1.address = "Красная площадь, 1";
  p1.category = "attraction";
  p1.description = "Главная площадь страны";
  p1.distance_m = 500;
  response.places.push_back(p1);
  Place p2;
  p2.name = "Кафе Пушкин";
  p2.address = "Тверской бульвар, 26";
  p2.category = "cafe";
  p2.description = "";
  p2.distance_m = 1200;
  response.places.push_back(p2);
  return response;
}

TEST(AppTest, FormatConsoleReportContainsWeather) {
  AppResponse r = MakeSampleResponse();
  std::string s = RecommendationApp::FormatConsoleReport(r);
  EXPECT_NE(s.find("Partly cloudy"), std::string::npos);
  EXPECT_NE(s.find("10"), std::string::npos);
}

TEST(AppTest, FormatConsoleReportContainsPlaceName) {
  std::string s = RecommendationApp::FormatConsoleReport(MakeSampleResponse());
  EXPECT_NE(s.find("Красная площадь"), std::string::npos);
}

TEST(AppTest, FormatConsoleReportContainsAddress) {
  std::string s = RecommendationApp::FormatConsoleReport(MakeSampleResponse());
  EXPECT_NE(s.find("Красная площадь, 1"), std::string::npos);
}

TEST(AppTest, FormatConsoleReportContainsDistance) {
  std::string s = RecommendationApp::FormatConsoleReport(MakeSampleResponse());
  EXPECT_NE(s.find("500"), std::string::npos);
}

TEST(AppTest, FormatConsoleReportShowsAtMostFivePlaces) {
  AppResponse r = MakeSampleResponse();
  for (int i = 0; i < 10; ++i) {
    Place p;
    p.name = "Place " + std::to_string(i);
    p.distance_m = i * 100;
    r.places.push_back(p);
  }
  std::string s = RecommendationApp::FormatConsoleReport(r);
  EXPECT_NE(s.find("5."), std::string::npos);
  EXPECT_EQ(s.find("6."), std::string::npos);
}

TEST(AppTest, FormatConsoleReportContainsDescription) {
  AppResponse r = MakeSampleResponse();
  r.places[0].description = "Красивое место";
  std::string s = RecommendationApp::FormatConsoleReport(r);
  EXPECT_NE(s.find("Красивое место"), std::string::npos);
}

TEST(AppTest, FormatConsoleReportEmptyPlaces) {
  AppResponse r = MakeSampleResponse();
  r.places.clear();
  std::string s = RecommendationApp::FormatConsoleReport(r);
  EXPECT_NE(s.find("Погода"), std::string::npos);
  EXPECT_EQ(s.find("1."), std::string::npos);
}

TEST(AppTest, FormatConsoleReportBadWeather) {
  AppResponse r = MakeSampleResponse();
  r.weather.precip_mm = 5.0;
  r.weather.wind_kmph = 50.0;
  r.bad_weather = true;
  std::string s = RecommendationApp::FormatConsoleReport(r);
  EXPECT_NE(s.find("5.0"), std::string::npos);
}

TEST(AppTest, ResponseToJsonWeatherFields) {
  auto j = json::parse(RecommendationApp::ResponseToJson(MakeSampleResponse()));
  EXPECT_EQ(j["weather"]["temp"].get<double>(), 10.0);
  EXPECT_EQ(j["weather"]["desc"].get<std::string>(), "Partly cloudy");
  EXPECT_EQ(j["weather"]["wind"].get<double>(), 15.0);
  EXPECT_EQ(j["weather"]["precip"].get<double>(), 0.0);
}

TEST(AppTest, ResponseToJsonPlaces) {
  auto j = json::parse(RecommendationApp::ResponseToJson(MakeSampleResponse()));
  ASSERT_EQ(j["places"].size(), 2u);
  EXPECT_EQ(j["places"][0]["name"].get<std::string>(), "Красная площадь");
  EXPECT_EQ(j["places"][0]["distance"].get<int>(), 500);
  EXPECT_EQ(j["places"][0]["description"].get<std::string>(),
            "Главная площадь страны");
}

TEST(AppTest, ResponseToJsonLocation) {
  auto j = json::parse(RecommendationApp::ResponseToJson(MakeSampleResponse()));
  EXPECT_EQ(j["location"]["city"].get<std::string>(), "Москва");
  EXPECT_FALSE(j["location"]["display_name"].get<std::string>().empty());
}

TEST(AppTest, ResponseToJsonGoodWeatherIcon) {
  AppResponse r = MakeSampleResponse();
  r.bad_weather = false;
  auto j = json::parse(RecommendationApp::ResponseToJson(r));
  EXPECT_NE(j["weather"]["icon"].get<std::string>(), "🌧️");
}

TEST(AppTest, ResponseToJsonBadWeatherIcon) {
  AppResponse r = MakeSampleResponse();
  r.bad_weather = true;
  auto j = json::parse(RecommendationApp::ResponseToJson(r));
  EXPECT_EQ(j["weather"]["icon"].get<std::string>(), "🌧️");
}

TEST(AppTest, ResponseToJsonEmptyPlaces) {
  AppResponse r = MakeSampleResponse();
  r.places.clear();
  auto j = json::parse(RecommendationApp::ResponseToJson(r));
  EXPECT_TRUE(j["places"].is_array());
  EXPECT_EQ(j["places"].size(), 0u);
}

TEST(AppTest, ResponseToJsonIsValid) {
  EXPECT_NO_THROW(
      json::parse(RecommendationApp::ResponseToJson(MakeSampleResponse())));
}

TEST(AppTest, ResponseToJsonHasAllFields) {
  auto j = json::parse(RecommendationApp::ResponseToJson(MakeSampleResponse()));
  EXPECT_TRUE(j.contains("weather"));
  EXPECT_TRUE(j.contains("places"));
  EXPECT_TRUE(j.contains("location"));
  EXPECT_TRUE(j["weather"].contains("temp"));
  EXPECT_TRUE(j["weather"].contains("desc"));
  EXPECT_TRUE(j["weather"].contains("icon"));
  EXPECT_TRUE(j["weather"].contains("wind"));
  EXPECT_TRUE(j["weather"].contains("precip"));
  EXPECT_TRUE(j["location"].contains("city"));
  EXPECT_TRUE(j["location"].contains("display_name"));
}

TEST(CacheTest, MakeCacheKeyDiffersForDescriptionFlag) {
  AppRequest req;
  req.city = "Москва";
  AppConfig c1, c2;
  c1.with_description = false;
  c2.with_description = true;
  EXPECT_NE(MakeCacheKey(req, c1), MakeCacheKey(req, c2));
}

TEST(CacheTest, MakeCacheKeyDiffersForDifferentCities) {
  AppRequest r1, r2;
  r1.city = "Москва";
  r2.city = "Санкт-Петербург";
  AppConfig cfg;
  EXPECT_NE(MakeCacheKey(r1, cfg), MakeCacheKey(r2, cfg));
}

TEST(CacheTest, MakeCacheKeyDiffersForDifferentCoords) {
  AppRequest r1, r2;
  r1.lat = 55.75;
  r1.lon = 37.61;
  r2.lat = 59.93;
  r2.lon = 30.31;
  AppConfig cfg;
  EXPECT_NE(MakeCacheKey(r1, cfg), MakeCacheKey(r2, cfg));
}

TEST(CacheTest, MakeCacheKeySameForSameRequest) {
  AppRequest req;
  req.city = "Москва";
  req.lat = 55.75;
  req.lon = 37.61;
  AppConfig cfg;
  EXPECT_EQ(MakeCacheKey(req, cfg), MakeCacheKey(req, cfg));
}

TEST(CacheTest, MakeCacheKeyContainsCityName) {
  AppRequest req;
  req.city = "Самара";
  AppConfig cfg;
  EXPECT_NE(MakeCacheKey(req, cfg).find("Самара"), std::string::npos);
}

TEST(CacheTest, MakeCacheKeyContainsDescSuffix) {
  AppRequest req;
  AppConfig cfg;
  cfg.with_description = true;
  EXPECT_NE(MakeCacheKey(req, cfg).find("desc"), std::string::npos);
}

TEST(CacheTest, MakeCacheKeyContainsNodescSuffix) {
  AppRequest req;
  AppConfig cfg;
  cfg.with_description = false;
  EXPECT_NE(MakeCacheKey(req, cfg).find("nodesc"), std::string::npos);
}

TEST(CacheTest, IsCacheValidReturnsFalseForMissingFile) {
  EXPECT_FALSE(IsCacheValid("/tmp/nonexistent_xyz_cache.json", 1200));
}

TEST(CacheTest, IsCacheValidReturnsTrueForFreshFile) {
  std::string tmp = "/tmp/cache_fresh_" + std::to_string(getpid());
  std::string file = tmp + "/test.json";
  WriteCache(file, MakeSampleResponse());
  EXPECT_TRUE(IsCacheValid(file, 1200));
  std::filesystem::remove_all(tmp);
}

TEST(CacheTest, IsCacheValidReturnsFalseForZeroTTL) {
  std::string tmp = "/tmp/cache_zero_" + std::to_string(getpid());
  std::string file = tmp + "/test.json";
  WriteCache(file, MakeSampleResponse());
  EXPECT_FALSE(IsCacheValid(file, 0));
  std::filesystem::remove_all(tmp);
}

TEST(CacheTest, IsCacheValidReturnsFalseForNegativeTTL) {
  std::string tmp = "/tmp/cache_neg_" + std::to_string(getpid());
  std::string file = tmp + "/test.json";
  WriteCache(file, MakeSampleResponse());
  EXPECT_FALSE(IsCacheValid(file, -1));
  std::filesystem::remove_all(tmp);
}

TEST(CacheTest, WriteCacheCreatesFile) {
  std::string tmp = "/tmp/cache_write_" + std::to_string(getpid());
  std::string file = tmp + "/test.json";
  WriteCache(file, MakeSampleResponse());
  EXPECT_TRUE(std::filesystem::exists(file));
  std::filesystem::remove_all(tmp);
}

TEST(CacheTest, WriteCacheCreatesNestedDirectories) {
  std::string base = "/tmp/cache_nest_" + std::to_string(getpid());
  std::string file = base + "/a/b/c/test.json";
  WriteCache(file, MakeSampleResponse());
  EXPECT_TRUE(std::filesystem::exists(file));
  std::filesystem::remove_all(base);
}

TEST(CacheTest, WriteCacheProducesValidJson) {
  std::string tmp = "/tmp/cache_valid_" + std::to_string(getpid());
  std::string file = tmp + "/test.json";
  WriteCache(file, MakeSampleResponse());
  std::ifstream f(file);
  std::string content((std::istreambuf_iterator<char>(f)),
                      std::istreambuf_iterator<char>());
  EXPECT_NO_THROW(json::parse(content));
  std::filesystem::remove_all(tmp);
}

TEST(CacheTest, WriteCacheOverwritesExistingFile) {
  std::string tmp = "/tmp/cache_overwrite_" + std::to_string(getpid());
  std::string file = tmp + "/test.json";
  WriteCache(file, MakeSampleResponse());

  AppResponse r2 = MakeSampleResponse();
  r2.location.city = "Питер";
  WriteCache(file, r2);

  AppResponse restored = ReadCache(file);
  EXPECT_EQ(restored.location.city, "Питер");
  std::filesystem::remove_all(tmp);
}

TEST(CacheTest, ReadCacheRestoresCity) {
  std::string tmp = "/tmp/cache_city_" + std::to_string(getpid());
  std::string file = tmp + "/test.json";
  AppResponse orig = MakeSampleResponse();
  WriteCache(file, orig);
  EXPECT_EQ(ReadCache(file).location.city, orig.location.city);
  std::filesystem::remove_all(tmp);
}

TEST(CacheTest, ReadCacheRestoresDisplayName) {
  std::string tmp = "/tmp/cache_dn_" + std::to_string(getpid());
  std::string file = tmp + "/test.json";
  AppResponse orig = MakeSampleResponse();
  WriteCache(file, orig);
  EXPECT_EQ(ReadCache(file).location.full_name, orig.location.full_name);
  std::filesystem::remove_all(tmp);
}

TEST(CacheTest, ReadCacheRestoresCoordinates) {
  std::string tmp = "/tmp/cache_coord_" + std::to_string(getpid());
  std::string file = tmp + "/test.json";
  AppResponse orig = MakeSampleResponse();
  WriteCache(file, orig);
  AppResponse r = ReadCache(file);
  EXPECT_DOUBLE_EQ(r.location.lat, orig.location.lat);
  EXPECT_DOUBLE_EQ(r.location.lon, orig.location.lon);
  std::filesystem::remove_all(tmp);
}

TEST(CacheTest, ReadCacheRestoresWeatherFields) {
  std::string tmp = "/tmp/cache_weath_" + std::to_string(getpid());
  std::string file = tmp + "/test.json";
  AppResponse orig = MakeSampleResponse();
  WriteCache(file, orig);
  AppResponse r = ReadCache(file);
  EXPECT_DOUBLE_EQ(r.weather.temp_c, orig.weather.temp_c);
  EXPECT_EQ(r.weather.desc, orig.weather.desc);
  EXPECT_EQ(r.weather.icon, orig.weather.icon);
  EXPECT_DOUBLE_EQ(r.weather.wind_kmph, orig.weather.wind_kmph);
  EXPECT_DOUBLE_EQ(r.weather.precip_mm, orig.weather.precip_mm);
  std::filesystem::remove_all(tmp);
}

TEST(CacheTest, ReadCacheRestoresBadWeather) {
  std::string tmp = "/tmp/cache_badw_" + std::to_string(getpid());
  std::string file = tmp + "/test.json";
  AppResponse orig = MakeSampleResponse();
  orig.bad_weather = true;
  WriteCache(file, orig);
  EXPECT_TRUE(ReadCache(file).bad_weather);
  std::filesystem::remove_all(tmp);
}

TEST(CacheTest, ReadCacheRestoresPlacesCount) {
  std::string tmp = "/tmp/cache_pcount_" + std::to_string(getpid());
  std::string file = tmp + "/test.json";
  AppResponse orig = MakeSampleResponse();
  WriteCache(file, orig);
  EXPECT_EQ(ReadCache(file).places.size(), orig.places.size());
  std::filesystem::remove_all(tmp);
}

TEST(CacheTest, ReadCacheRestoresPlaceFields) {
  std::string tmp = "/tmp/cache_pfields_" + std::to_string(getpid());
  std::string file = tmp + "/test.json";
  AppResponse orig = MakeSampleResponse();
  WriteCache(file, orig);
  AppResponse r = ReadCache(file);
  EXPECT_EQ(r.places[0].name, orig.places[0].name);
  EXPECT_EQ(r.places[0].address, orig.places[0].address);
  EXPECT_EQ(r.places[0].category, orig.places[0].category);
  EXPECT_EQ(r.places[0].description, orig.places[0].description);
  EXPECT_EQ(r.places[0].distance_m, orig.places[0].distance_m);
  std::filesystem::remove_all(tmp);
}

TEST(CacheTest, ReadCacheRestoresEmptyPlaces) {
  std::string tmp = "/tmp/cache_empty_" + std::to_string(getpid());
  std::string file = tmp + "/test.json";
  AppResponse orig = MakeSampleResponse();
  orig.places.clear();
  WriteCache(file, orig);
  EXPECT_TRUE(ReadCache(file).places.empty());
  std::filesystem::remove_all(tmp);
}

TEST(CacheTest, WriteThenValidThenRead) {
  std::string tmp = "/tmp/cache_full_" + std::to_string(getpid());
  std::string file = tmp + "/test.json";
  AppResponse orig = MakeSampleResponse();
  WriteCache(file, orig);
  EXPECT_TRUE(IsCacheValid(file, 1200));
  AppResponse r = ReadCache(file);
  EXPECT_EQ(r.location.city, orig.location.city);
  EXPECT_EQ(r.weather.desc, orig.weather.desc);
  std::filesystem::remove_all(tmp);
}

TEST(AppConfigTest, DefaultTimeoutIsReasonable) {
  AppConfig c;
  EXPECT_GT(c.timeout_ms, 0);
  EXPECT_LE(c.timeout_ms, 60000);
}

TEST(AppConfigTest, DefaultRadiusIsReasonable) {
  AppConfig c;
  EXPECT_GT(c.search_radius_m, 0.0);
  EXPECT_LE(c.search_radius_m, 50000.0);
}

TEST(AppConfigTest, DefaultWithDescriptionIsFalse) {
  EXPECT_FALSE(AppConfig().with_description);
}

TEST(AppConfigTest, DefaultGigachatKeyIsEmpty) {
  EXPECT_TRUE(AppConfig().gigachat_key.empty());
}

TEST(AppStructsTest, AppRequestDefaultValues) {
  AppRequest r;
  EXPECT_DOUBLE_EQ(r.lat, 0.0);
  EXPECT_DOUBLE_EQ(r.lon, 0.0);
  EXPECT_TRUE(r.city.empty());
}

TEST(AppStructsTest, AppResponseDefaultValues) {
  AppResponse r;
  EXPECT_FALSE(r.bad_weather);
  EXPECT_TRUE(r.places.empty());
}

TEST(AppStructsTest, LocationDefaultValues) {
  Location l;
  EXPECT_DOUBLE_EQ(l.lat, 0.0);
  EXPECT_DOUBLE_EQ(l.lon, 0.0);
  EXPECT_TRUE(l.city.empty());
  EXPECT_TRUE(l.full_name.empty());
}

TEST(AppStructsTest, WeatherDefaultValues) {
  Weather w;
  EXPECT_DOUBLE_EQ(w.temp_c, 0.0);
  EXPECT_DOUBLE_EQ(w.precip_mm, 0.0);
  EXPECT_DOUBLE_EQ(w.wind_kmph, 0.0);
  EXPECT_TRUE(w.desc.empty());
}

TEST(AppStructsTest, PlaceDefaultValues) {
  Place p;
  EXPECT_EQ(p.distance_m, 0);
  EXPECT_TRUE(p.name.empty());
  EXPECT_TRUE(p.address.empty());
  EXPECT_TRUE(p.description.empty());
}

TEST(ReadConfigTest, ReadsGigachatKeyFromEnvVar) {
  setenv("GIGACHAT_KEY", "test_key_123", 1);
  AppConfig config = RecommendationApp::ReadConfig();
  EXPECT_EQ(config.gigachat_key, "test_key_123");
  unsetenv("GIGACHAT_KEY");
}

TEST(ReadConfigTest, ReturnsEmptyKeyIfNoEnvAndNoFile) {
  unsetenv("GIGACHAT_KEY");
  AppConfig config = RecommendationApp::ReadConfig();
  EXPECT_NO_THROW(RecommendationApp::ReadConfig());
}

TEST(ReadConfigTest, ReadsGigachatKeyFromDotEnvFile) {
  unsetenv("GIGACHAT_KEY");
  std::string tmp = "/tmp/config_test_" + std::to_string(getpid());
  std::filesystem::create_directories(tmp);
  std::ofstream env_file(tmp + "/.env");
  env_file << "GIGACHAT_KEY=my_test_key\n";
  env_file.close();
  auto old_dir = std::filesystem::current_path();
  std::filesystem::current_path(tmp);

  AppConfig config = RecommendationApp::ReadConfig();
  EXPECT_EQ(config.gigachat_key, "my_test_key");

  std::filesystem::current_path(old_dir);
  std::filesystem::remove_all(tmp);
}

TEST(ReadConfigTest, EnvVarTakesPriorityOverFile) {
  std::string tmp = "/tmp/config_priority_" + std::to_string(getpid());
  std::filesystem::create_directories(tmp);
  std::ofstream env_file(tmp + "/.env");
  env_file << "GIGACHAT_KEY=file_key\n";
  env_file.close();

  setenv("GIGACHAT_KEY", "env_key", 1);

  auto old_dir = std::filesystem::current_path();
  std::filesystem::current_path(tmp);

  AppConfig config = RecommendationApp::ReadConfig();
  EXPECT_EQ(config.gigachat_key, "env_key");

  std::filesystem::current_path(old_dir);
  unsetenv("GIGACHAT_KEY");
  std::filesystem::remove_all(tmp);
}

TEST(ReadConfigTest, IgnoresUnknownKeysInDotEnv) {
  unsetenv("GIGACHAT_KEY");

  std::string tmp = "/tmp/config_unknown_" + std::to_string(getpid());
  std::filesystem::create_directories(tmp);
  std::ofstream env_file(tmp + "/.env");
  env_file << "UNKNOWN_KEY=value\nGIGACHAT_KEY=real_key\n";
  env_file.close();

  auto old_dir = std::filesystem::current_path();
  std::filesystem::current_path(tmp);

  AppConfig config = RecommendationApp::ReadConfig();
  EXPECT_EQ(config.gigachat_key, "real_key");

  std::filesystem::current_path(old_dir);
  std::filesystem::remove_all(tmp);
}

TEST(TTaskSchedulerTest, FutureArgumentIsPassedCorrectly) {
  TTaskScheduler scheduler;

  TTask source = scheduler.Add([]() { return 21; });
  TFuture<const int &> future = source.GetFutureResult<const int &>();

  TTask result = scheduler.Add([](const int &val) { return val * 2; },
                               task_scheduler_detail::Move(future));

  EXPECT_EQ(result.GetResultSync<int>(), 42);
}

TEST(TTaskSchedulerTest, MovableFutureArgumentIsPassedCorrectly) {
  TTaskScheduler scheduler;

  TTask source =
      scheduler.Add([]() { return std::unique_ptr<int>(new int(21)); });

  TFuture<std::unique_ptr<int>> future =
      source.GetFutureResult<std::unique_ptr<int>>();

  TTask result =
      scheduler.Add([](std::unique_ptr<int> &&val) { return *val * 2; },
                    task_scheduler_detail::Move(future));

  EXPECT_EQ(result.GetResultSync<int>(), 42);
}

TEST(TTaskSchedulerTest, RvalueValueArgumentIsPassedCorrectly) {
  TTaskScheduler scheduler;

  int x = 21;
  TTask result = scheduler.Add([](int val) { return val * 2; }, x);

  EXPECT_EQ(result.GetResultSync<int>(), 42);
}

TEST(TTaskSchedulerTest, LvalueRefArgumentIsPassedCorrectly) {
  TTaskScheduler scheduler;

  int x = 21;
  TTask result = scheduler.Add([](int &val) { return val * 2; }, std::ref(x));

  EXPECT_EQ(result.GetResultSync<int>(), 42);
}

TEST(TTaskSchedulerTest, ExecuteAllDoesNotRerunCompletedTasks) {
  TTaskScheduler scheduler;
  int runs = 0;

  TTask task = scheduler.Add([&]() {
    ++runs;
    return 42;
  });

  scheduler.ExecuteAll();
  scheduler.ExecuteAll();
  scheduler.ExecuteAll();

  EXPECT_EQ(runs, 1);
}

}  // namespace
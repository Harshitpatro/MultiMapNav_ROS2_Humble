#pragma once

#include <string>
#include <optional>
#include <sqlite3.h>

struct WormholePose
{
  double x;
  double y;
  double yaw;
};

struct Wormhole
{
  std::string from_map;
  std::string to_map;
  WormholePose from_pose;
  WormholePose to_pose;
};

class WormholeDB
{
public:
  explicit WormholeDB(const std::string &db_path);
  ~WormholeDB();

  bool isConnected() const;

  std::optional<Wormhole> getWormhole(
    const std::string &from_map,
    const std::string &to_map
  );

private:
  sqlite3 *db_;
};

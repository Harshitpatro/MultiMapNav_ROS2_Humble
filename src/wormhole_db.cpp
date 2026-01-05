#include "testbed_navigation/wormhole_db.hpp"
#include <iostream>

WormholeDB::WormholeDB(const std::string &db_path)
: db_(nullptr)
{
  if (sqlite3_open(db_path.c_str(), &db_) != SQLITE_OK)
  {
    std::cerr << "Failed to open wormhole DB: "
              << sqlite3_errmsg(db_) << std::endl;
    db_ = nullptr;
  }
}

WormholeDB::~WormholeDB()
{
  if (db_)
  {
    sqlite3_close(db_);
  }
}

bool WormholeDB::isConnected() const
{
  return db_ != nullptr;
}

std::optional<Wormhole> WormholeDB::getWormhole(
  const std::string &from_map,
  const std::string &to_map
)
{
  if (!db_)
  {
    return std::nullopt;
  }

  const char *query =
    "SELECT from_x, from_y, from_yaw, "
    "       to_x,   to_y,   to_yaw "
    "FROM wormholes "
    "WHERE from_map = ? AND to_map = ? "
    "LIMIT 1;";

  sqlite3_stmt *stmt;

  if (sqlite3_prepare_v2(db_, query, -1, &stmt, nullptr) != SQLITE_OK)
  {
    std::cerr << "SQL prepare failed: "
              << sqlite3_errmsg(db_) << std::endl;
    return std::nullopt;
  }

  sqlite3_bind_text(stmt, 1, from_map.c_str(), -1, SQLITE_STATIC);
  sqlite3_bind_text(stmt, 2, to_map.c_str(), -1, SQLITE_STATIC);

  Wormhole wormhole;
  wormhole.from_map = from_map;
  wormhole.to_map   = to_map;

  int rc = sqlite3_step(stmt);
  if (rc == SQLITE_ROW)
  {
    wormhole.from_pose.x   = sqlite3_column_double(stmt, 0);
    wormhole.from_pose.y   = sqlite3_column_double(stmt, 1);
    wormhole.from_pose.yaw = sqlite3_column_double(stmt, 2);

    wormhole.to_pose.x     = sqlite3_column_double(stmt, 3);
    wormhole.to_pose.y     = sqlite3_column_double(stmt, 4);
    wormhole.to_pose.yaw   = sqlite3_column_double(stmt, 5);
  }
  else
  {
    sqlite3_finalize(stmt);
    return std::nullopt;
  }

  sqlite3_finalize(stmt);
  return wormhole;
}

#ifndef API_CONTROLLER_HPP
#define API_CONTROLLER_HPP

#include <crow.h>

#include "db/datamanager.hpp"
#include "ws_session_hub.hpp"

class ApiController {
 private:
  DataManager& db;
  WsSessionHub& hub;

 public:
  ApiController(DataManager& dataManager, WsSessionHub& wsHub);

  void registrarRutas(crow::SimpleApp& app);
};

#endif  // API_CONTROLLER_HPP

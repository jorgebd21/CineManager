#ifndef WS_SESSION_HUB_HPP
#define WS_SESSION_HUB_HPP

#include <crow.h>

#include <cstddef>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>

#include "db/seat_event.hpp"

class WsSessionHub {
 private:
  std::mutex hubMutex;
  std::unordered_map<int, std::unordered_set<crow::websocket::connection*>>
      subscribersBySession;
  std::unordered_map<crow::websocket::connection*, int> sessionByConn;

 public:
  WsSessionHub() = default;
  ~WsSessionHub() = default;

  WsSessionHub(const WsSessionHub&) = delete;
  WsSessionHub& operator=(const WsSessionHub&) = delete;

  void suscribir(int idSesion, crow::websocket::connection& conn);
  void desuscribir(crow::websocket::connection& conn);
  void broadcast(const SeatEvent& event);

  [[nodiscard]] std::size_t contarSuscriptores(int idSesion);
  [[nodiscard]] static std::string serializarEvento(const SeatEvent& event);
};

#endif  // WS_SESSION_HUB_HPP

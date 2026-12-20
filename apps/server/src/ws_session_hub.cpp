#include "ws_session_hub.hpp"

void WsSessionHub::suscribir(int idSesion, crow::websocket::connection& conn) {
  std::lock_guard<std::mutex> lock(hubMutex);
  auto prevIt = sessionByConn.find(&conn);
  if (prevIt != sessionByConn.end() && prevIt->second != idSesion) {
    auto oldSetIt = subscribersBySession.find(prevIt->second);
    if (oldSetIt != subscribersBySession.end()) {
      oldSetIt->second.erase(&conn);
      if (oldSetIt->second.empty()) {
        subscribersBySession.erase(oldSetIt);
      }
    }
  }
  subscribersBySession[idSesion].insert(&conn);
  sessionByConn[&conn] = idSesion;
}

void WsSessionHub::desuscribir(crow::websocket::connection& conn) {
  std::lock_guard<std::mutex> lock(hubMutex);
  auto it = sessionByConn.find(&conn);
  if (it == sessionByConn.end()) {
    return;
  }

  const int idSesion = it->second;
  sessionByConn.erase(it);

  auto setIt = subscribersBySession.find(idSesion);
  if (setIt != subscribersBySession.end()) {
    setIt->second.erase(&conn);
    if (setIt->second.empty()) {
      subscribersBySession.erase(setIt);
    }
  }
}

void WsSessionHub::broadcast(const SeatEvent& event) {
  const std::string payload = serializarEvento(event);

  // Mantener hubMutex serializa send_text() frente a desuscribir() en onclose,
  // evitando use-after-free si un cliente cierra la conexión durante el envío.
  // En Crow, send_text() solo encola asíncronamente en Asio (asio::post).
  std::lock_guard<std::mutex> lock(hubMutex);
  auto it = subscribersBySession.find(event.idSesion);
  if (it == subscribersBySession.end()) {
    return;
  }

  for (crow::websocket::connection* conn : it->second) {
    if (conn != nullptr) {
      conn->send_text(payload);
    }
  }
}

std::size_t WsSessionHub::contarSuscriptores(int idSesion) {
  std::lock_guard<std::mutex> lock(hubMutex);
  auto it = subscribersBySession.find(idSesion);
  if (it == subscribersBySession.end()) {
    return 0;
  }
  return it->second.size();
}

std::string WsSessionHub::serializarEvento(const SeatEvent& event) {
  crow::json::wvalue msg;
  msg["type"] = (event.type == SeatEventType::RESERVED) ? "RESERVED" : "EXPIRED";
  msg["sesion_id"] = event.idSesion;
  msg["fila"] = event.fila;
  msg["columna"] = event.columna;
  msg["estado"] = event.estado;
  msg["timestamp"] = static_cast<long long>(event.timestamp);
  return msg.dump();
}

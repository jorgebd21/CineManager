#include <crow.h>
#include <iostream>

#include "api_controller.hpp"
#include "db/datamanager.hpp"
#include "ws_session_hub.hpp"

int main() {
  std::cout << "=====================================================" << std::endl;
  std::cout << " 🎬 Iniciando Servidor HTTP REST/WS CineManager v2.1.0" << std::endl;
  std::cout << "=====================================================" << std::endl;

  DataManager db;
  WsSessionHub wsHub;
  db.setSeatEventCallback([&wsHub](const SeatEvent& event) {
    wsHub.broadcast(event);
  });

  crow::SimpleApp app;

  ApiController api(db, wsHub);
  api.registrarRutas(app);

  std::cout << "🚀 Servidor web escuchando en http://localhost:8080" << std::endl;
  std::cout << "📡 WebSocket tiempo real activo en ws://localhost:8080/ws/sesiones/<id>" << std::endl;
  std::cout << "📌 Presiona Ctrl+C para detener el servidor." << std::endl;

  app.port(8080).multithreaded().run();

  db.setSeatEventCallback(nullptr);
  db.detenerDemonioLimpieza();

  return 0;
}

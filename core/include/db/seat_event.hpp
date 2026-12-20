#ifndef SEAT_EVENT_HPP
#define SEAT_EVENT_HPP

#include <cstdint>
#include <functional>
#include <string>

enum class SeatEventType {
  RESERVED,
  EXPIRED
};

struct SeatEvent {
  SeatEventType type;
  int idSesion;
  int fila;
  int columna;
  std::string estado;
  std::int64_t timestamp;
};

using SeatEventCallback = std::function<void(const SeatEvent&)>;

#endif  // SEAT_EVENT_HPP

#include <gtest/gtest.h>

#include <atomic>
#include <barrier>
#include <chrono>
#include <condition_variable>
#include <ctime>
#include <future>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

#include "db/datamanager.hpp"

class SeatEventsTest : public ::testing::Test {
 protected:
  const std::string dbPath = "test_events.db";

  void SetUp() override {
    SqliteDatabase db{dbPath};
    (void)SqliteStatement(
              db.getDb(),
              "CREATE TABLE IF NOT EXISTS cines ("
              "id INTEGER PRIMARY KEY AUTOINCREMENT, nombre TEXT NOT NULL, "
              "direccion TEXT);")
        .step();
    (void)SqliteStatement(
              db.getDb(),
              "CREATE TABLE IF NOT EXISTS peliculas ("
              "id INTEGER PRIMARY KEY AUTOINCREMENT, titulo TEXT NOT NULL, "
              "genero TEXT NOT NULL, duracion INTEGER NOT NULL);")
        .step();
    (void)SqliteStatement(
              db.getDb(),
              "CREATE TABLE IF NOT EXISTS salas ("
              "id INTEGER PRIMARY KEY AUTOINCREMENT, cine_id INTEGER NOT NULL, "
              "numero_sala INTEGER NOT NULL, filas INTEGER NOT NULL, columnas "
              "INTEGER NOT NULL);")
        .step();
    (void)SqliteStatement(
              db.getDb(),
              "CREATE TABLE IF NOT EXISTS sesiones ("
              "id INTEGER PRIMARY KEY AUTOINCREMENT, pelicula_id INTEGER NOT "
              "NULL, sala_id INTEGER NOT NULL, fecha_hora TEXT NOT NULL, "
              "precio_entrada REAL NOT NULL);")
        .step();
    (void)SqliteStatement(
              db.getDb(),
              "CREATE TABLE IF NOT EXISTS reservas ("
              "id INTEGER PRIMARY KEY AUTOINCREMENT, sesion_id INTEGER NOT "
              "NULL, fila INTEGER NOT NULL, columna INTEGER NOT NULL, estado "
              "TEXT NOT NULL DEFAULT 'PENDIENTE', timestamp_creacion INTEGER "
              "NOT NULL DEFAULT 0, tipo TEXT, precio REAL, UNIQUE(sesion_id, "
              "fila, columna));")
        .step();

    (void)SqliteStatement(db.getDb(), "DELETE FROM reservas;").step();
    (void)SqliteStatement(db.getDb(), "DELETE FROM sesiones;").step();
    (void)SqliteStatement(db.getDb(), "DELETE FROM salas;").step();
    (void)SqliteStatement(db.getDb(), "DELETE FROM peliculas;").step();
    (void)SqliteStatement(db.getDb(), "DELETE FROM cines;").step();

    (void)SqliteStatement(
              db.getDb(),
              "INSERT INTO cines (id, nombre) VALUES (1, 'Cine Eventos WS');")
        .step();
    (void)SqliteStatement(
              db.getDb(),
              "INSERT INTO peliculas (id, titulo, genero, duracion) VALUES "
              "(1, 'Realtime Movie', 'CIENCIA_FICCION', 130);")
        .step();
    (void)SqliteStatement(
              db.getDb(),
              "INSERT INTO salas (id, cine_id, numero_sala, filas, columnas) "
              "VALUES (1, 1, 1, 10, 10);")
        .step();
    (void)SqliteStatement(
              db.getDb(),
              "INSERT INTO sesiones (id, pelicula_id, sala_id, fecha_hora, "
              "precio_entrada) VALUES (10, 1, 1, datetime('now', '+2 hours'), "
              "8.0);")
        .step();
  }
};

// 1. 100 hilos compitiendo por la misma butaca -> exactamente 1 evento RESERVED
TEST_F(SeatEventsTest, Contencion100HilosEmiteExactamenteUnEventoReserved) {
  DataManager dm{dbPath};
  constexpr int NUM_HILOS = 100;
  constexpr int idSesion = 10;
  constexpr int targetFila = 4;
  constexpr int targetColumna = 4;

  std::mutex eventsMtx;
  std::vector<SeatEvent> recibidos;
  dm.setSeatEventCallback([&eventsMtx, &recibidos](const SeatEvent& ev) {
    std::lock_guard<std::mutex> lock(eventsMtx);
    recibidos.push_back(ev);
  });

  std::barrier syncPoint(NUM_HILOS);
  std::vector<std::future<int>> futures;
  std::vector<std::jthread> workers;
  futures.reserve(NUM_HILOS);
  workers.reserve(NUM_HILOS);

  for (int i = 0; i < NUM_HILOS; ++i) {
    std::promise<int> prom;
    futures.push_back(prom.get_future());
    workers.emplace_back(
        [&dm, &syncPoint, i, p = std::move(prom)]() mutable {
          syncPoint.arrive_and_wait();
          Reserva r(-1, idSesion, targetFila, targetColumna, "COMPRADO",
                    1700000000 + i, "Adulto", 8.0f);
          p.set_value(dm.crearReserva(r));
        });
  }

  int exitosas = 0;
  for (auto& f : futures) {
    ASSERT_EQ(f.wait_for(std::chrono::seconds(10)), std::future_status::ready);
    if (f.get() > 0) {
      exitosas++;
    }
  }

  EXPECT_EQ(exitosas, 1);

  std::lock_guard<std::mutex> lock(eventsMtx);
  ASSERT_EQ(recibidos.size(), 1u);
  EXPECT_EQ(recibidos[0].type, SeatEventType::RESERVED);
  EXPECT_EQ(recibidos[0].idSesion, idSesion);
  EXPECT_EQ(recibidos[0].fila, targetFila);
  EXPECT_EQ(recibidos[0].columna, targetColumna);
  EXPECT_EQ(recibidos[0].estado, "COMPRADO");
}

// 2. crearReservasMultiples exitoso -> N eventos RESERVED; con rollback -> 0 eventos
TEST_F(SeatEventsTest, CrearReservasMultiplesExitoYRollback) {
  DataManager dm{dbPath};
  constexpr int idSesion = 10;

  std::mutex eventsMtx;
  std::vector<SeatEvent> recibidos;
  dm.setSeatEventCallback([&eventsMtx, &recibidos](const SeatEvent& ev) {
    std::lock_guard<std::mutex> lock(eventsMtx);
    recibidos.push_back(ev);
  });

  std::vector<Reserva> loteValido = {
      Reserva(-1, idSesion, 1, 0, "COMPRADO", 1700000100, "Adulto", 8.0f),
      Reserva(-1, idSesion, 1, 1, "COMPRADO", 1700000100, "Adulto", 8.0f),
      Reserva(-1, idSesion, 1, 2, "COMPRADO", 1700000100, "Adulto", 8.0f)};

  ASSERT_TRUE(dm.crearReservasMultiples(idSesion, loteValido));
  {
    std::lock_guard<std::mutex> lock(eventsMtx);
    ASSERT_EQ(recibidos.size(), 3u);
    for (int i = 0; i < 3; ++i) {
      EXPECT_EQ(recibidos[i].type, SeatEventType::RESERVED);
      EXPECT_EQ(recibidos[i].idSesion, idSesion);
      EXPECT_EQ(recibidos[i].fila, 1);
      EXPECT_EQ(recibidos[i].columna, i);
      EXPECT_EQ(recibidos[i].estado, "COMPRADO");
    }
    recibidos.clear();
  }

  // Lote solapado en (1, 2): debe hacer rollback íntegro y emitir 0 eventos
  std::vector<Reserva> loteConColision = {
      Reserva(-1, idSesion, 1, 3, "COMPRADO", 1700000200, "Adulto", 8.0f),
      Reserva(-1, idSesion, 1, 2, "COMPRADO", 1700000200, "Adulto", 8.0f),
      Reserva(-1, idSesion, 1, 4, "COMPRADO", 1700000200, "Adulto", 8.0f)};

  EXPECT_FALSE(dm.crearReservasMultiples(idSesion, loteConColision));
  {
    std::lock_guard<std::mutex> lock(eventsMtx);
    EXPECT_TRUE(recibidos.empty());
  }
}

// 3. Purga del demonio std::jthread sobre PENDIENTE caducada -> 1 evento EXPIRED;
//    inexistente o COMPRADO -> 0 eventos
TEST_F(SeatEventsTest, PurgaDemonioEmiteExpiredSoloEnPendientesCaducadas) {
  const std::time_t ahora = std::time(nullptr);
  constexpr int idSesion = 10;

  {
    SqliteDatabase db{dbPath};
    ReservaRepository repo{db};

    // Caducada PENDIENTE (> 300s): debe purgarse y emitir 1 EXPIRED
    ASSERT_GT(repo.crear(Reserva(-1, idSesion, 0, 0, "PENDIENTE", ahora - 360,
                                 "Adulto", 8.0f)),
              0);
    // Activa PENDIENTE (< 300s): NO debe purgarse (0 eventos)
    ASSERT_GT(repo.crear(Reserva(-1, idSesion, 0, 1, "PENDIENTE", ahora - 20,
                                 "Adulto", 8.0f)),
              0);
    // Antigua COMPRADO (> 300s pero confirmada): NO debe purgarse (0 eventos)
    ASSERT_GT(repo.crear(Reserva(-1, idSesion, 0, 2, "COMPRADO", ahora - 600,
                                 "Adulto", 8.0f)),
              0);

    // Verificar sqlite3_changes > 0 al borrar ID inexistente directamente en repo
    EXPECT_FALSE(repo.eliminar(999999));
    EXPECT_FALSE(repo.eliminarPendiente(999999));
  }

  std::mutex eventsMtx;
  std::condition_variable cvEvent;
  std::vector<SeatEvent> recibidos;

  DataManager dm{dbPath};
  dm.setSeatEventCallback([&eventsMtx, &cvEvent, &recibidos](const SeatEvent& ev) {
    {
      std::lock_guard<std::mutex> lock(eventsMtx);
      recibidos.push_back(ev);
    }
    cvEvent.notify_all();
  });

  // Eliminar reserva inexistente vía DataManager -> false y 0 eventos
  EXPECT_FALSE(dm.eliminarReserva(999999));

  // Esperar al ciclo de limpieza del demonio (5s) con margen seguro
  {
    std::unique_lock<std::mutex> lock(eventsMtx);
    bool notificado = cvEvent.wait_for(
        lock, std::chrono::milliseconds(6500),
        [&recibidos]() { return !recibidos.empty(); });
    ASSERT_TRUE(notificado) << "No se recibio el evento EXPIRED del demonio.";
    ASSERT_EQ(recibidos.size(), 1u);
    EXPECT_EQ(recibidos[0].type, SeatEventType::EXPIRED);
    EXPECT_EQ(recibidos[0].idSesion, idSesion);
    EXPECT_EQ(recibidos[0].fila, 0);
    EXPECT_EQ(recibidos[0].columna, 0);
    EXPECT_EQ(recibidos[0].estado, "LIBRE");
  }
}

// 4. Anti-deadlock: callback que consulta dm.obtenerReservasDeSesion(idSesion) no bloquea
TEST_F(SeatEventsTest, CallbackReentranteSinDeadlock) {
  DataManager dm{dbPath};
  constexpr int idSesion = 10;
  std::atomic<int> conteoConsultasEnCallback{0};

  dm.setSeatEventCallback([&dm, &conteoConsultasEnCallback](const SeatEvent& ev) {
    // Si DataManager mantuviese *sesionMtx o db.getMutex() bloqueados aquí,
    // esta llamada produciría un deadlock inmediato.
    auto actuales = dm.obtenerReservasDeSesion(ev.idSesion);
    if (ev.type == SeatEventType::RESERVED) {
      EXPECT_FALSE(actuales.empty());
    }
    conteoConsultasEnCallback.fetch_add(1);
  });

  auto tarea = std::async(std::launch::async, [&dm]() {
    int idIndividual = dm.crearReserva(
        Reserva(-1, idSesion, 2, 0, "COMPRADO", 1700000000, "Adulto", 8.0f));
    EXPECT_GT(idIndividual, 0);

    std::vector<Reserva> lote = {
        Reserva(-1, idSesion, 2, 1, "COMPRADO", 1700000000, "Adulto", 8.0f),
        Reserva(-1, idSesion, 2, 2, "COMPRADO", 1700000000, "Adulto", 8.0f)};
    EXPECT_TRUE(dm.crearReservasMultiples(idSesion, lote));

    EXPECT_TRUE(dm.eliminarReserva(idIndividual));
  });

  ASSERT_EQ(tarea.wait_for(std::chrono::seconds(5)), std::future_status::ready)
      << "Deadlock detectado al invocar DataManager dentro del SeatEventCallback.";
  tarea.get();

  // 1 RESERVED individual + 2 RESERVED múltiples + 1 EXPIRED al eliminar = 4
  EXPECT_EQ(conteoConsultasEnCallback.load(), 4);
}

// 5. Destrucción segura con demonio activo y callback registrado
TEST_F(SeatEventsTest, DestruccionSeguraConDemonioActivoYCallbackRegistrado) {
  std::atomic<int> eventosTotales{0};

  for (int iter = 0; iter < 5; ++iter) {
    {
      SqliteDatabase db{dbPath};
      ReservaRepository repo{db};
      (void)SqliteStatement(db.getDb(), "DELETE FROM reservas;").step();
      (void)repo.crear(Reserva(-1, 10, 0, iter, "PENDIENTE",
                               std::time(nullptr) - 500, "Adulto", 8.0f));
    }

    auto dm = std::make_unique<DataManager>(dbPath);
    dm->setSeatEventCallback([&eventosTotales](const SeatEvent&) {
      eventosTotales.fetch_add(1);
    });

    (void)dm->crearReserva(Reserva(-1, 10, 5, iter, "COMPRADO",
                                   std::time(nullptr), "Adulto", 8.0f));
    std::this_thread::sleep_for(std::chrono::milliseconds(40));

    // Desregistro explícito y destrucción limpia sin fugas ni carreras
    dm->setSeatEventCallback(nullptr);
    dm->detenerDemonioLimpieza();
    dm.reset();
  }

  EXPECT_GE(eventosTotales.load(), 5);
}

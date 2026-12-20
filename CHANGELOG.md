# Registro de Cambios (Changelog)

Todas las modificaciones notables introducidas en este proyecto están documentadas en este archivo.

El formato se basa estrictamente en [Keep a Changelog](https://keepachangelog.com/es-ES/1.1.0/), y este proyecto adhiere a [Semantic Versioning](https://semver.org/lang/es/).

---

## [2.1.0] - 2026-12-20

### 🚀 Añadido (Added)
* **Streaming de Eventos de Butacas en Tiempo Real (WebSockets):** Nuevo canal bidireccional nativo en Crow (`ws://localhost:8080/ws/sesiones/<id>`) respaldado por `WsSessionHub` *thread-safe* para difundir instantáneamente reservas (`RESERVED`) y liberaciones por caducidad (`EXPIRED`) en formato JSON a todos los clientes suscritos a una sesión.
* **Observer Desacoplado en el Dominio (`SeatEvent`):** Nuevo contrato puro en `libCineManagerCore.a` (`core/include/db/seat_event.hpp`) y registro seguro `DataManager::setSeatEventCallback()` que despacha notificaciones **fuera** de los bloqueos de sesión y base de datos para evitar *deadlocks* y latencia de red en el *hot path* transaccional.
* **Nueva Suite `SeatEventsTest` (GoogleTest):** 5 nuevas pruebas automatizadas (elevando el total a **37/37 pruebas en 8 suites**) que validan emisión única bajo contención extrema de 100 hilos, lotes transaccionales con *rollback*, purga selectiva del demonio `std::jthread`, callbacks reentrantes sin *deadlock* y destrucción segura.

### 🐛 Corregido (Fixed)
* **Verificación Estricta de Filas Afectadas en Borrado (`sqlite3_changes`):** `ReservaRepository::eliminar()` y el nuevo borrado atómico `ReservaRepository::eliminarPendiente()` comprueban ahora `sqlite3_changes() > 0`, impidiendo falsos positivos y eventos `EXPIRED` espurios sobre identificadores inexistentes o reservas ya confirmadas (`COMPRADO`).

---

## [2.0.0] - 2026-08-17

### 🚀 Añadido (Added)
* **Arquitectura Hexagonal:** Desacoplamiento total del núcleo de negocio en la librería estática `libCineManagerCore.a`.
* **Microservicio REST API (Crow C++):** Servidor HTTP multihilo en puerto `8080` con rutas versionadas (`/api/v1/health`, `/api/v1/cines`, `/api/v1/peliculas`, `/api/v1/sesiones`, `/api/v1/salas`, `/api/v1/reservas`, `/api/v1/auth/login`, `/api/v1/auth/register`).
* **Cliente de Escritorio Qt6:** Aplicación gráfica `CineManagerGUI` reactiva con tema oscuro moderno, navegación interactiva mediante tarjetas dinámicas (`CineCardWidget`, `MovieCardWidget`), mapa de butacas matricial y modal `LoginDialog`.
* **Motor Vectorial de Códigos QR:** Integración matemática de la biblioteca C++20 de Nayuki bajo el estándar ISO/IEC 18004 con renderizado nítido (*Nearest-Neighbor*) en los tickets de compra.
* **Exclusión Mutua de Grano Fino:** Control de concurrencia particionado por sesión (`std::mutex` en mapa hash protegido) para compras paralelas sin contención global.
* **Hilo Demonio Supervisor:** `std::jthread` (C++20) con `std::condition_variable_any` para purga automática de reservas en estado `PENDIENTE` tras 5 minutos de inactividad.
* **Suite Automatizada GoogleTest:** 32 pruebas integrales organizadas en 7 suites (`UsuarioRepoTest`, `ReservaRepoTest`, `CinemaReposTest`, `ConcurrencyTest`, `ExpirationToctouTest`, `DatabaseIntegrityTest`, `DomainRulesTest`), incluyendo pruebas de estrés con 100 hilos simultáneos.
* **Contenerización y DevOps:** `Dockerfile` multietapa optimizado (builder + runner), `docker-compose.yml` con soporte de healthcheck y pipeline de integración continua con GitHub Actions (`.github/workflows/ci.yml`).
* **Especificación OpenAPI 3.0:** Contrato formal completo en `docs/openapi.yaml`.

### 🔄 Modificado (Changed)
* **Persistencia Relacional:** Activación forzosa de claves foráneas con `PRAGMA foreign_keys = ON;` y eliminación en cascada (`ON DELETE CASCADE`).
* **Concurrencia de Base de Datos:** Habilitación de Write-Ahead Logging (`PRAGMA journal_mode = WAL;`) y ventana de tiempo de espera (`PRAGMA busy_timeout = 5000;`) para lecturas y escrituras no bloqueantes.
* **Mapeo Relacional Optimizado:** Eliminación del problema de consultas $N+1$ en sesiones mediante consultas relacionales enriquecidas (`JOIN` entre películas, salas y sesiones).
* **Seguridad de Acceso:** Algoritmo de hashing SHA-256 para contraseñas de usuarios en el repositorio.

### 🐛 Corregido (Fixed)
* **Condición de Carrera TOCTOU:** Corrección en el borrado y confirmación de reservas en `DataManager::eliminarReserva()`.
* **Colisiones de Butacas Concurrentes:** Atomicidad estricta mediante transacciones RAII (`SqliteTransaction`) respaldadas por la restricción de unicidad relacional `UNIQUE(sesion_id, fila, columna)`.
* **Carga de Hojas de Estilo en GUI:** Algoritmo multi-ruta resiliente para localizar `style.qss` en diversos entornos de ejecución (relativo, absoluto y en contenedor).

---

## [1.1.0] - 2026-07-16

### 🚀 Añadido (Added)
* **Motor Relacional SQLite3:** Sustitución del motor de persistencia plano basado en ficheros CSV por base de datos relacional `cine.db`.
* **Clases de Infraestructura RAII:** Wrappers `SqliteDatabase`, `SqliteStatement` y `SqliteTransaction`.
* **Repositorios Desacoplados:** Implementación del patrón Repositorio para `Cine`, `Pelicula`, `Sala`, `Sesion` y `Usuario`.

### 🔄 Modificado (Changed)
* Transición de punteros crudos y arreglos de tamaño fijo a contenedores seguros de la biblioteca estándar de C++ (`std::vector`, `std::unique_ptr`).

---

## [1.0.0] - 2026-06-22

### 🚀 Añadido (Added)
* **Línea Base del Proyecto:** Primera versión funcional con interfaz de línea de comandos (CLI) para administración y taquilla.
* **Modelos Básicos de Negocio:** Clases base en memoria para cines, películas, salas y reservas.
* **Persistencia Preliminar:** Serialización y carga mediante archivos de texto plano CSV.

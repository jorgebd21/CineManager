# Arquitectura de Software — CineManager v2.0

> **Estado:** Documentación Técnica de Arquitectura Oficial  
> **Estándar:** C++20 / Arquitectura Hexagonal (Puertos y Adaptadores)  
> **Ámbito:** Core Library, Microservicio REST API, Cliente Nativo Qt6 y Persistencia SQLite  

---

## 1. Visión General del Sistema

CineManager es una solución integral desacoplada para la venta y gestión transaccional de complejos cinematográficos. Su diseño arquitectónico se fundamenta en la **Arquitectura Hexagonal (Ports and Adapters)**, permitiendo aislar por completo las reglas del dominio y la concurrencia crítica dentro de una biblioteca estática compartida (`libCineManagerCore.a`), independiente de interfaces de usuario o protocolos de comunicación de red.

```mermaid
graph TB
    subgraph "Adaptadores Primarios / Driving (Entrada)"
        GUI["🖥️ CineManagerGUI<br/>(Qt6 Widgets + ApiClient)<br/>apps/gui/"]
        SERVER["⚡ CineManagerServer<br/>(Crow REST API Controller)<br/>apps/server/"]
        CLI_A["⌨️ CineManager<br/>(Consola Admin)<br/>apps/console/"]
        CLI_C["⌨️ CineManagerClient<br/>(Consola Cliente)<br/>apps/console/"]
        CURL["🌐 Clientes HTTP / Automatizaciones"]
    end

    subgraph "Núcleo de Dominio — libCineManagerCore.a"
        DM["🔧 DataManager (Facade & Concurrency Gateway)<br/>core/include/db/datamanager.hpp"]

        subgraph "Capa de Repositorios (Ports & Persistence)"
            CR["CineRepository"]
            PR["PeliculaRepository"]
            SR["SalaRepository"]
            SER["SesionRepository"]
            RR["ReservaRepository"]
            UR["UsuarioRepository"]
        end

        subgraph "Utilidades del Núcleo"
            QR["qrcodegen<br/>(Motor QR Nayuki C++20 ISO/IEC 18004)"]
            SEC["security<br/>(Hashing SHA-256)"]
            TU["time_utils<br/>(Conversión ISO8601 & Epoch)"]
        end

        subgraph "Entidades de Dominio Puro"
            M1["Cine"]
            M2["Pelicula (Genero Enum)"]
            M3["Sala"]
            M4["Sesion"]
            M5["Reserva (Tarifas Dinámicas)"]
            M6["Usuario (DNI PK, Roles)"]
        end

        subgraph "Infraestructura SQLite RAII"
            DB["SqliteDatabase (RAII, WAL, Busy Timeout)"]
            STMT["SqliteStatement (Prepared Statements)"]
            TX["SqliteTransaction (Auto-Rollback / Commit)"]
        end
    end

    subgraph "Adaptador Secundario / Driven (Persistencia)"
        SQLITE[("🗄️ SQLite3 Relacional<br/>data/cine.db (WAL Mode + Strict FK)")]
    end

    GUI -->|HTTP REST / JSON| SERVER
    CURL -->|HTTP REST / JSON| SERVER
    SERVER --> DM
    CLI_A --> DM
    CLI_C --> DM
    GUI -.-> QR

    DM --> CR & PR & SR & SER & RR & UR
    CR & PR & SR & SER & RR & UR --> DB
    CR & PR & SR & SER & RR & UR --> M1 & M2 & M3 & M4 & M5 & M6
    DB --> STMT & TX
    STMT & TX --> SQLITE
```

---

## 2. Desglose Estructural de Componentes

La jerarquía del árbol de código fuente refleja una estricta modularidad orientada a la separación de responsabilidades:

```
CineManager/
├── core/                         # Núcleo del dominio y persistencia (libCineManagerCore.a)
│   ├── include/
│   │   ├── db/                   # Gestión RAII de SQLite, DataManager (Fachada) y Repositorios
│   │   ├── models/               # Entidades de dominio (Cine, Pelicula, Sala, Sesion, Reserva, Usuario)
│   │   └── utils/                # Criptografía SHA-256, generador QR Nayuki y utilidades de tiempo
│   └── src/                      # Implementaciones de repositorios, base de datos y utilidades
├── apps/
│   ├── server/                   # Microservicio REST API con Crow C++ y Asio standalone
│   ├── gui/                      # Cliente de escritorio Qt6 (Widgets, Network, tema oscuro y diálogos)
│   └── console/                  # Consola interactiva para administración y venta directa
├── data/                         # Esquema DDL/DML de SQLite3, seed inicial y recursos gráficos
└── tests/                        # Suite automatizada GoogleTest (unitaria, integridad y estrés concurrente)
```

### 2.1 Núcleo de Dominio (`core/`)
* **Modelos Puros:** Objetos inmutables en memoria sin dependencia de librerías externas de interfaz ni persistencia.
* **Infraestructura RAII (`SqliteDatabase`, `SqliteStatement`, `SqliteTransaction`):** Control determinista de descriptores SQLite, liberación automática de cursores preparados y transacciones con retroceso automático (*auto-rollback*) en caso de excepción o fallo de aserción.
* **Repositorios Especializados:** Encapsulan consultas SQL parametrizadas para inmunidad frente a inyecciones SQL y mapean tuplas a objetos de dominio C++20.
* **Fachada `DataManager`:** Punto de entrada único para la ejecución de operaciones de negocio complejas y orquestación de la concurrencia.

### 2.2 Servidor Backend (`apps/server/`)
* Microservicio HTTP multihilo impulsado por **Crow C++** (`master` branch) y **Asio 1.30.2**.
* Expone la API RESTful v1 documentada bajo OpenAPI 3.0 en [`docs/openapi.yaml`](docs/openapi.yaml).
* Serialización JSON nativa para el catálogo de cines, cartelera de películas, proyecciones horarias y autenticación.

### 2.3 Cliente Gráfico (`apps/gui/`)
* Construido con **Qt6 (Widgets & Network)** y estilizado mediante hojas de estilo oscuras CSS/QSS (`apps/gui/ui/style.qss`).
* Desacoplamiento total de red mediante `ApiClient`: las peticiones HTTP se resuelven en segundo plano a través de callbacks `std::function`.
* **Nayuki QR Generator:** Genera códigos QR vectoriales ISO/IEC 18004 con nivel de corrección `MEDIUM` escalados por interpolación de vecino más próximo (*Nearest-Neighbor*).

---

## 3. Modelo de Concurrencia y Sincronización Transaccional

El desafío fundamental de una plataforma de taquilla radica en prevenir el sobre-bloqueo (*overbooking*) y las colisiones cuando múltiples usuarios intentan adquirir los mismos asientos de forma simultánea.

### 3.1 Exclusión Mutua de Grano Fino (*Fine-Grained Locking*)
En lugar de bloquear la base de datos de manera global, `DataManager` implementa exclusión mutua particionada por identificador de sesión:

```cpp
// core/src/db/datamanager.cpp
std::shared_ptr<std::mutex> DataManager::obtenerMutexSesion(int idSesion) {
  std::lock_guard<std::mutex> lock(mapMutex);
  auto it = sessionMutexes.find(idSesion);
  if (it == sessionMutexes.end()) {
    auto mtx = std::make_shared<std::mutex>();
    sessionMutexes[idSesion] = mtx;
    return mtx;
  }
  return it->second;
}
```

* **Independencia de Sesiones:** Compras concurrentes para distintas funciones o salas operan en paralelo sin contención.
* **Inserción Atómica de Lotes:** La reserva de una o más butacas se realiza en un único paso transaccional protegido por el mutex de la sesión y la restricción relacional `UNIQUE(sesion_id, fila, columna)`.

### 3.2 Diagrama de Secuencia: Reserva Concurrente Atómica

```mermaid
sequenceDiagram
    autonumber
    actor ClienteA as 👤 Cliente A (Hilo 1)
    actor ClienteB as 👤 Cliente B (Hilo 2)
    participant Server as ⚡ CineManagerServer (Crow)
    participant DM as 🔧 DataManager
    participant MutexS as 🔒 Mutex Sesión #42
    participant Repo as 📦 ReservaRepository
    participant DB as 🗄️ SQLite3 (cine.db)

    ClienteA->>Server: POST /api/v1/reservas (Sesión 42, Asiento F3-C4)
    ClienteB->>Server: POST /api/v1/reservas (Sesión 42, Asiento F3-C4)
    
    par Hilo 1 adquiere el bloqueo de la sesión
        Server->>DM: crearReservasMultiples(idSesion=42, [F3-C4])
        DM->>MutexS: lock_guard(sessionMutex[42]) -> Adquirido ✅
        DM->>Repo: crearMultiples([F3-C4])
        Repo->>DB: BEGIN TRANSACTION;
        Repo->>DB: INSERT INTO reservas (sesion_id=42, fila=3, columna=4)
        DB-->>Repo: SQLITE_DONE (Inserción confirmada)
        Repo->>DB: COMMIT;
        Repo-->>DM: true
        DM->>MutexS: unlock
        DM-->>Server: HTTP 201 Created {"status": "exito"}
        Server-->>ClienteA: 201 Created (Entrada Confirmada)
    and Hilo 2 espera el bloqueo de la sesión
        Server->>DM: crearReservasMultiples(idSesion=42, [F3-C4])
        DM->>MutexS: lock_guard(sessionMutex[42]) -> Esperando... ⏳
        Note over DM,MutexS: Hilo 2 espera hasta la liberación del Mutex
        MutexS-->>DM: Mutex Adquirido ✅
        DM->>Repo: crearMultiples([F3-C4])
        Repo->>DB: BEGIN TRANSACTION;
        Repo->>DB: INSERT INTO reservas (sesion_id=42, fila=3, columna=4)
        DB-->>Repo: SQLITE_CONSTRAINT_UNIQUE (Fallo: Asiento ocupado)
        Repo->>DB: ROLLBACK;
        Repo-->>DM: false
        DM->>MutexS: unlock
        DM-->>Server: HTTP 409 Conflict {"error": "Butacas ocupadas"}
        Server-->>ClienteB: 409 Conflict (Asiento no disponible)
    end
```

### 3.3 Hilo Demonio Supervisor de Expiración
Para evitar que asientos en estado `PENDIENTE` queden bloqueados indefinidamente, `DataManager` aloja un demonio en segundo plano implementado con `std::jthread` (C++20) y `std::condition_variable_any`:
* Se ejecuta a intervalos de 5 segundos.
* Realiza una consulta con filtrado temporal: `(ahora - timestampCreacion) >= 300 segundos (5 minutos)`.
* Adquiere el mutex de la sesión y elimina atómicamente las reservas vencidas, restaurando la disponibilidad de las butacas.
* Al cerrar la aplicación, el `std::stop_token` despierta inmediatamente el hilo y asegura una detención limpia sin retardos (*graceful stop*).

---

## 4. Estrategia de Manejo de Errores y Resiliencia

1. **Inmunidad a Fallos en Cascada:**
   * La biblioteca SQLite opera con `PRAGMA foreign_keys = ON;`, asegurando que ninguna sesión o reserva apunte a entidades inexistentes.
   * La cláusula `ON DELETE CASCADE` mantiene la consistencia relacional al retirar películas o salas del sistema.
2. **Modo WAL (Write-Ahead Logging):**
   * Configurado vía `PRAGMA journal_mode = WAL;`.
   * Permite que múltiples hilos lectores (consultas de cartelera y mapa de asientos) operen de forma concurrente sin bloquear ni ser bloqueados por el hilo que ejecuta inserciones de compra.
3. **Manejo de Tiempos de Espera (`PRAGMA busy_timeout = 5000;`):**
   * Evita bloqueos inmediatos por contención de disco, otorgando una ventana de espera de hasta 5 segundos antes de arrojar `SQLITE_BUSY`.
4. **Respuestas HTTP Semánticas:**
   * El controlador API traduce sistemáticamente excepciones y resultados a códigos de respuesta estándar (`200`, `201`, `400`, `401`, `404`, `409`, `500`).

---

## 5. Referencias y Enlaces Técnicos

* [Documentación Técnica Detallada (`docs/dev_documentation.md`)](docs/dev_documentation.md)
* [Contrato Formal OpenAPI 3.0 (`docs/openapi.yaml`)](docs/openapi.yaml)
* [Roadmap de Desarrollo y Backlog Técnico (`docs/roadmap.md`)](docs/roadmap.md)
* [Guía de Contribución (`CONTRIBUTING.md`)](CONTRIBUTING.md)

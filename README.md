<div align="center">

<!-- Hero Banner Vectorial Panorámico -->
<p align="center">
  <img src="docs/assets/cinemanager_hero_banner.svg" alt="CineManager Hero Banner" width="100%" style="border-radius: 12px; box-shadow: 0 12px 40px rgba(0,0,0,0.6);" />
</p>

### **Plataforma Transaccional de Taquilla & Microservicio REST API en C++20**

*Motor de alto rendimiento para gestión de complejos cinematográficos, concurrencia de grano fino sin colisiones, backend asíncrono Crow y cliente nativo reactivo en Qt6.*

<br/>

<!-- Rejilla de Badges Oficiales -->
<p align="center">
  <a href="https://en.cppreference.com/w/cpp/20"><img src="https://img.shields.io/badge/Standard-C%2B%2B20-00599C?style=for-the-badge&logo=c%2B%2B&logoColor=white" alt="C++20" /></a>
  <a href="https://crowcpp.org/"><img src="https://img.shields.io/badge/Backend-Crow%20REST%20:8080-8A2BE2?style=for-the-badge&logo=crow&logoColor=white" alt="Crow C++" /></a>
  <a href="https://www.qt.io/"><img src="https://img.shields.io/badge/Desktop-Qt6%20Widgets-41CD52?style=for-the-badge&logo=qt&logoColor=white" alt="Qt6" /></a>
  <a href="https://www.sqlite.org/"><img src="https://img.shields.io/badge/Engine-SQLite3%20WAL-003B57?style=for-the-badge&logo=sqlite&logoColor=white" alt="SQLite3" /></a>
  <br/>
  <a href="#tests"><img src="https://img.shields.io/badge/Tests-37%2F37%20Passing%20(100%25)-34A853?style=for-the-badge&logo=google&logoColor=white" alt="GoogleTest" /></a>
  <a href="https://www.docker.com/"><img src="https://img.shields.io/badge/Docker-Multi--stage%20Compose-2496ED?style=for-the-badge&logo=docker&logoColor=white" alt="Docker" /></a>
  <a href="ARCHITECTURE.md"><img src="https://img.shields.io/badge/Architecture-Hexagonal%20Ports-E25A1C?style=for-the-badge" alt="Architecture" /></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-MIT-F1C40F?style=for-the-badge" alt="License: MIT" /></a>
</p>

<br/>

<!-- Tarjetas Rápidas de Valor Técnico -->
| ⚡ **C++20 Core** | 🔒 **Zero-Collisions** | 🚀 **Microservicio Web** | 🖥️ **Qt6 Desktop** | 🎫 **ISO QR Engine** |
| :---: | :---: | :---: | :---: | :---: |
| Dominio aislado y puro | Mutex granular por sesión | API RESTful asíncrona | Tema oscuro y reactivo | Matriz vectorial Nayuki |
| `libCineManagerCore.a` | Transacciones ACID WAL | Puerto `:8080` (Crow) | Cliente desacoplado HTTP | Norma ISO/IEC 18004 |

<br/>

<!-- Barra de Navegación Rápida -->
**[⚡ Quick Start](#quickstart)** • **[📸 Showcase](#showcase-visual)** • **[🏗️ Arquitectura](ARCHITECTURE.md)** • **[📡 REST API](#rest-api)** • **[🧪 Tests & CI](#tests)** • **[🤝 Contribuir](CONTRIBUTING.md)** • **[📋 Changelog](CHANGELOG.md)**

</div>

<p align="center">
  <img src="docs/assets/divider.svg" alt="Section Divider" width="100%" />
</p>

<a id="quickstart"></a>
## ⚡ Quick Start: En Marcha en 60 Segundos

Despliega el microservicio de producción sin lidiar con dependencias de compilación locales mediante **Docker Compose**:

```bash
# 1. Clonar el repositorio
git clone https://github.com/jorgebd21/CineManager.git
cd CineManager

# 2. Levantar el servicio en segundo plano (build multietapa + seed inicial de datos)
docker compose up -d --build
```

### Comprobar el Microservicio y Salida de Terminal

```bash
# 3. Verificar estado operativo de la API
curl -s http://localhost:8080/api/v1/health | jq .
```

```json
{
  "status": "ok",
  "app": "CineManager REST API v2.1.0 (C++20 Hexagonal)"
}
```

```bash
# 4. Consultar cartelera disponible en vivo
curl -s "http://localhost:8080/api/v1/peliculas?cine_id=1" | jq .
```

```json
{
  "peliculas": [
    {
      "id": 1,
      "titulo": "Dune: Parte Dos",
      "genero": "CIENCIA_FICCION",
      "duracion": 166
    },
    {
      "id": 2,
      "titulo": "Oppenheimer",
      "genero": "DRAMA",
      "duracion": 180
    }
  ]
}
```

<details>
<summary><b>🛠️ Ver Guía de Compilación Nativa (CMake & Ninja)</b></summary>

Si prefieres compilar y depurar nativamente en tu sistema anfitrión:

```bash
# Prerrequisitos (Debian / Ubuntu)
sudo apt-get update && sudo apt-get install -y \
    build-essential cmake ninja-build libsqlite3-dev qt6-base-dev sqlite3 curl

# Configuración y compilación paralela
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)

# Inicializar base de datos con catálogo inicial
mkdir -p data
sqlite3 data/cine.db < data/db_init.sql

# Ejecutar el cliente gráfico Qt6
./build/bin/CineManagerGUI

# O ejecutar el microservicio REST API
./build/bin/CineManagerServer
```

</details>

<details>
<summary><b>🔍 Ver Depuración con Sanitizadores de Memoria (ASan & Valgrind)</b></summary>

CineManager incluye un script automatizado `build.sh` que audita punteros, carreras y memory leaks:

```bash
# Compilación con AddressSanitizer (ASan) y UndefinedBehaviorSanitizer (UBSan)
./build.sh

# Auditoría exhaustiva de fugas con Valgrind
./build.sh --valgrind
```

</details>

<details>
<summary><b>🖥️ Ver Ejecución de la GUI en Docker (Permisos X11 / Forwarding)</b></summary>

Para proyectar la ventana Qt6 desde un contenedor Docker en Linux:

```bash
# 1. Conceder permisos de acceso al servidor X11 local
xhost +local:docker

# 2. Ejecutar compartiendo el socket X11 y DISPLAY
docker run -it --rm \
  -e DISPLAY=$DISPLAY \
  -v /tmp/.X11-unix:/tmp/.X11-unix:rw \
  -v ./data:/app/data \
  cinemanager /app/bin/CineManagerGUI

# 3. Revocar permisos al terminar la sesión
xhost -local:docker
```

</details>

<p align="center">
  <img src="docs/assets/divider.svg" alt="Section Divider" width="100%" />
</p>

## 📌 ¿Por qué CineManager?

Los sistemas de venta de entradas tradicionales se enfrentan a un problema clásico de **alta contención**: decenas de usuarios compitiendo por los mismos asientos exactamente en el mismo segundo. Los bloqueos globales (*table locks*) paralizan toda la cartelera, mientras que la falta de aislamiento transaccional genera reservas duplicadas (*overbooking*).

**CineManager resuelve esto mediante tres pilares:**
1. **Exclusión Mutua de Grano Fino (*Fine-Grained Locking*):** Bloqueos independientes por identificador de sesión. Compras para *Dune* en la Sala 1 jamás ralentizan las compras de *Gladiator* en la Sala 2.
2. **Motor SQLite3 WAL + Claves Foráneas Estrictas:** Lectores y escritores no compiten entre sí. Transacciones ACID atómicas con *Auto-Rollback* determinista ante cualquier colisión.
3. **Hilo Supervisor Demonio:** Un vigilante en segundo plano (`std::jthread` C++20) despierta periódicamente para liberar reservas abandonadas tras 5 minutos, devolviendo las butacas a la venta en tiempo real.

<p align="center">
  <img src="docs/assets/divider.svg" alt="Section Divider" width="100%" />
</p>

<a id="showcase-visual"></a>
## 📸 Showcase Visual: Experiencia de Usuario en CineManagerGUI

Flujo completo capturado directamente desde la aplicación de escritorio nativa **CineManagerGUI** (Qt6 con tema oscuro moderno `style.qss`):

---

### 🔐 1. Autenticación — Login por DNI y Registro Guiado

| Iniciar Sesión | Registrar Cuenta |
| :---: | :---: |
| <img src="docs/assets/login.jpg" alt="Pantalla de Login" width="400px" style="border-radius: 8px;" /> | <img src="docs/assets/register.jpg" alt="Pantalla de Registro" width="400px" style="border-radius: 8px;" /> |

*Autenticación segura por DNI con hashing SHA-256. El botón **Continuar como invitado** permite al usuario explorar la cartelera sin fricción hasta el momento exacto del checkout.*

---

### 🎬 2. Exploración de Complejos y Cartelera Interactiva

| Selección de Complejo | Cartelera con Filtro en Vivo |
| :---: | :---: |
| <img src="docs/assets/cine.jpg" alt="Selección de Cine" width="480px" style="border-radius: 8px;" /> | <img src="docs/assets/cartelera.jpg" alt="Cartelera de Películas" width="480px" style="border-radius: 8px;" /> |

*Tarjetas interactivas `CineCardWidget` y `MovieCardWidget` con buscador en tiempo real y filtrado instantáneo por género (`ACCION`, `DRAMA`, `CIENCIA_FICCION`, `TERROR`, `ANIMACION`).*

> [!NOTE]
> Las imágenes de portada de los complejos de cine y los carteles de las películas mostrados en la aplicación han sido **generados con Inteligencia Artificial** con fines demostrativos.

---

### 📅 3. Selección de Horario y Mapa de Butacas en Tiempo Real

| Horarios por Día | Mapa Matricial de Sala |
| :---: | :---: |
| <img src="docs/assets/sesion.jpg" alt="Selección de Sesión" width="480px" style="border-radius: 8px;" /> | <img src="docs/assets/sala.jpg" alt="Mapa de Butacas" width="480px" style="border-radius: 8px;" /> |

*Horarios agrupados cronológicamente con detección y aviso automático de salas llenas `(LLENA)`. El mapa interactivo representa visualmente asientos **Libres** 🟢, **Ocupados** 🔴 y **Tu Selección** 🟡 con soporte de multiselección basada en `std::set`.*

---

### 🎟️ 4. Tarifas Dinámicas y Ticket Digital con QR Escaneable

| Diálogo de Tarifas Dinámicas | Ticket con QR Vectorial ISO |
| :---: | :---: |
| <img src="docs/assets/tipo_butaca.jpg" alt="Selección de Tipo de Butaca" width="440px" style="border-radius: 8px;" /> | <img src="docs/assets/ticket.jpg" alt="Ticket con QR" width="440px" style="border-radius: 8px;" /> |

*`TarifasDialog` desglosa el precio según el perfil de cada espectador (Adulto 7,50 €, Niño 5,00 €, Jubilado/Estudiante 5,50 €). El ticket final incorpora un **código QR real escaneable** generado algorítmicamente bajo norma ISO/IEC 18004 con el motor matemático Nayuki C++20.*

---

### ⚠️ 5. Resiliencia de Conexión: Manejo Elegante de Desconexión

<div align="center">

<img src="docs/assets/error_api.png" alt="Error de conexión con la API" width="520px" style="border-radius: 8px; box-shadow: 0 4px 20px rgba(0,0,0,0.5);" />

*Si el microservicio `CineManagerServer` no está activo, la GUI informa al usuario de manera pedagógica con comandos de solución directa.*

</div>

<p align="center">
  <img src="docs/assets/divider.svg" alt="Section Divider" width="100%" />
</p>

## 🏗️ Arquitectura de Alto Nivel

CineManager separa estrictamente el núcleo transaccional de los canales de entrada y salida mediante **Arquitectura Hexagonal**:

```mermaid
graph TB
    %% Estilos de Nodos para soporte Dual Claro / Oscuro
    classDef clientNode fill:#1E293B,stroke:#38BDF8,stroke-width:2px,color:#F8FAFC;
    classDef coreNode fill:#0F172A,stroke:#10B981,stroke-width:2px,color:#F8FAFC;
    classDef dbNode fill:#1E1B4B,stroke:#A855F7,stroke-width:2px,color:#F8FAFC;

    subgraph ADAPTERS_IN ["🔌 Adaptadores de Entrada (Primary / Driving Adapters)"]
        GUI["🖥️ CineManagerGUI (Qt6 Widgets)<br/>Cliente Asíncrono ApiClient"]:::clientNode
        SERVER["⚡ CineManagerServer (Crow C++20)<br/>Microservicio REST :8080"]:::clientNode
        CLI_A["⌨️ CineManager (Admin CLI)"]:::clientNode
        CLI_C["⌨️ CineManagerClient (Client CLI)"]:::clientNode
        HTTP_EXT["🌐 Clientes Web / Móviles Externos"]:::clientNode
    end

    subgraph CORE_DOMAIN ["🛡️ Núcleo Transaccional — libCineManagerCore.a"]
        DM["🔧 DataManager (Facade & Concurrency Gateway)<br/>Mutex granular por idSesion + Demonio de Purga"]:::coreNode
        
        subgraph REPOSITORIES ["Capa de Repositorios"]
            REPOS["CineRepo • PeliculaRepo • SalaRepo<br/>SesionRepo • ReservaRepo • UsuarioRepo"]:::coreNode
        end

        subgraph DOMAIN_MODELS ["Modelos de Dominio Puro"]
            MODELS["Cine • Pelicula • Sala • Sesion • Reserva • Usuario"]:::coreNode
        end

        subgraph UTILITIES ["Utilidades C++20"]
            UTILS["Nayuki QR Generator (ISO/IEC 18004)<br/>SHA-256 Hasher • TimeUtils"]:::coreNode
        end
    end

    subgraph ADAPTERS_OUT ["🗄️ Adaptador de Persistencia (Secondary / Driven)"]
        SQLITE[("SQLite3 Relational Engine<br/>cine.db (WAL Mode + PRAGMA Foreign Keys)")]:::dbNode
    end

    GUI -->|HTTP REST / JSON| SERVER
    HTTP_EXT -->|HTTP REST / JSON| SERVER
    SERVER --> DM
    CLI_A --> DM
    CLI_C --> DM
    GUI -.->|Genera QR Vectorial| UTILS

    DM --> REPOS
    REPOS --> MODELS
    REPOS --> SQLITE
```

> [!TIP]
> Si deseas profundizar en el ciclo de vida de transacciones, exclusión mutua fina y diagramas de secuencia concurrentes, consulta el documento exhaustivo de [**Arquitectura de Software (ARCHITECTURE.md)**](ARCHITECTURE.md).

<p align="center">
  <img src="docs/assets/divider.svg" alt="Section Divider" width="100%" />
</p>

<a id="rest-api"></a>
## 📡 Catálogo de Endpoints REST API

El microservicio expone endpoints versionados bajo el prefijo `/api/v1/`:

> [!NOTE]
> La definición interactiva completa con esquemas JSON y validaciones OpenAPI 3.0 se encuentra en [`docs/openapi.yaml`](docs/openapi.yaml).

| Método | Endpoint | Descripción | Payload Request (JSON) | Código Exitoso |
| :---: | :--- | :--- | :--- | :---: |
| `GET` | `/api/v1/health` | Estado del microservicio y versión de compilación | *Ninguno* | `200 OK` |
| `GET` | `/api/v1/cines` | Listado completo de complejos de cine registrados | *Ninguno* | `200 OK` |
| `GET` | `/api/v1/peliculas` | Cartelera global o filtrada por complejo (`?cine_id=1`) | *Ninguno* | `200 OK` |
| `GET` | `/api/v1/sesiones` | Sesiones enriquecidas con datos de film y sala | *Ninguno* | `200 OK` |
| `GET` | `/api/v1/sesiones/{id}/reservas` | Mapa de ocupación de butacas por sesión | *Ninguno* | `200 OK` |
| `GET` | `/api/v1/salas/{id}` | Geometría, filas, columnas y aforo de la sala | *Ninguno* | `200 OK` |
| `POST` | `/api/v1/auth/login` | Validación de credenciales de usuario por DNI | `{"dni": "...", "password": "..."}` | `200 OK` |
| `POST` | `/api/v1/auth/register` | Registro de nuevos usuarios con rol `CLIENTE` | `{"dni": "...", "nombre": "...", ...}` | `201 Created` |
| `POST` | `/api/v1/reservas` | Compra atómica y transaccional de asientos | `{"sesion_id": 1, "reservas": [...]}` | `201 Created` |
| `WS` | `/ws/sesiones/{id}` | Streaming en tiempo real de eventos de butacas (`RESERVED` / `EXPIRED`) | *Upgrade WebSocket* | `101 Switching Protocols` |

<details>
<summary><b>📦 Ver Ejemplo Completo de Compra de Asientos vía cURL</b></summary>

```bash
curl -X POST http://localhost:8080/api/v1/reservas \
  -H "Content-Type: application/json" \
  -d '{
    "sesion_id": 1,
    "reservas": [
      { "fila": 2, "columna": 3, "tipo": "Adulto", "precio": 7.50 },
      { "fila": 2, "columna": 4, "tipo": "Niño", "precio": 5.00 }
    ]
  }'
```

**Respuesta Exitosa (`201 Created`):**
```json
{
  "status": "exito",
  "reservas_creadas": 2
}
```

</details>

<p align="center">
  <img src="docs/assets/divider.svg" alt="Section Divider" width="100%" />
</p>

<a id="tests"></a>
## 🧪 Suite de Pruebas Automatizadas

CineManager implementa una batería integral con **37 pruebas automatizadas** sobre **GoogleTest**, ejecutables en un solo paso:

```bash
./build/bin/CineManagerTests
```

```text
[==========] Running 37 tests from 8 test suites.
[----------] 6 tests from UsuarioRepoTest (70 ms)
[----------] 5 tests from ReservaRepoTest (105 ms)
[----------] 5 tests from CinemaReposTest (68 ms)
[----------] 4 tests from ConcurrencyTest (337 ms)
  [ RUN      ] ConcurrencyTest.ContencionExtrema100HilosMismaButaca
  [       OK ] ConcurrencyTest.ContencionExtrema100HilosMismaButaca (28 ms)
  [ RUN      ] ConcurrencyTest.ReservaMasiva100HilosSinColision
  [       OK ] ConcurrencyTest.ReservaMasiva100HilosSinColision (177 ms)
[----------] 3 tests from ExpirationToctouTest (11718 ms)
[----------] 5 tests from DatabaseIntegrityTest (69 ms)
[----------] 4 tests from DomainRulesTest (60 ms)
[----------] 5 tests from SeatEventsTest (5482 ms)
[==========] 37 tests from 8 test suites ran. (17905 ms total)
[  PASSED  ] 37 tests.
```

| Suite de Test | Módulo Evaluado | Garantía de Ingeniería |
| :--- | :--- | :--- |
| **`UsuarioRepoTest`** | Autenticación y Credenciales | Hash SHA-256, unicidad DNI/Email y soporte UTF-8. |
| **`ReservaRepoTest`** | Venta Transaccional | Tarifas dinámicas y restricción estricta de butaca única. |
| **`CinemaReposTest`** | Gestión de Complejos | Integridad en cascada y consultas relacionales sin problemas $N+1$. |
| **`ConcurrencyTest`** | Estrés Multihilo | 100 hilos compitiendo por la misma butaca (1 gana, 99 rechazados). |
| **`ExpirationToctouTest`** | Demonio Supervisor | Cero carreras TOCTOU entre purga y compra de última hora. |
| **`DatabaseIntegrityTest`** | SQLite Relacional | Forzado de modo WAL y auto-rollback transaccional garantizado. |
| **`DomainRulesTest`** | Reglas de Negocio | Aforo total, tarifas mixtas e inmunidad absoluta a inyecciones SQL. |
| **`SeatEventsTest`** | Eventos Tiempo Real | Observer sin bloqueos (`RESERVED`/`EXPIRED`), anti-deadlock y parada limpia. |

<p align="center">
  <img src="docs/assets/divider.svg" alt="Section Divider" width="100%" />
</p>

## 📚 Suite de Documentación Oficial

| Documento | Enlace | Propósito y Contenido |
| :--- | :--- | :--- |
| **Arquitectura de Software** | [ARCHITECTURE.md](ARCHITECTURE.md) | Desglose hexagonal, patrones de concurrencia de grano fino, demonio de purga y diagramas de secuencia. |
| **Manual de Desarrollo Interno** | [`docs/dev_documentation.md`](docs/dev_documentation.md) | Especificación exhaustiva de bajo nivel, análisis de memoria y notas de estabilización técnica. |
| **Contrato REST OpenAPI 3.0** | [`docs/openapi.yaml`](docs/openapi.yaml) | Especificación formal interactiva Swagger/OpenAPI 3.0 de todos los endpoints y esquemas JSON. |
| **Guía de Contribución** | [CONTRIBUTING.md](CONTRIBUTING.md) | Estándares de estilo C++20, flujo con ASan/Valgrind, Conventional Commits y ciclo de Pull Requests. |
| **Registro de Versiones** | [CHANGELOG.md](CHANGELOG.md) | Historial cronológico de cambios bajo estándar *Keep a Changelog* y *Semantic Versioning* (SemVer 2.0.0). |
| **Política de Seguridad** | [SECURITY.md](SECURITY.md) | Procedimiento de reporte de vulnerabilidades, versiones soportadas y directrices de cifrado SHA-256. |
| **Código de Conducta** | [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md) | Normas comunitarias de convivencia profesional basadas en Contributor Covenant v2.1. |
| **Roadmap y Backlog** | [`docs/roadmap.md`](docs/roadmap.md) | Cronograma evolutivo, estado de funcionalidades e iniciativas futuras (Stripe, WebSockets, i18n). |
| **Catálogo de Assets Visuales** | [`docs/assets/assets_guide.md`](docs/assets/assets_guide.md) | Índice detallado de capturas de pantalla, especificaciones de resolución y recursos gráficos. |

<p align="center">
  <img src="docs/assets/divider.svg" alt="Section Divider" width="100%" />
</p>

## 📄 Licencia

Este proyecto está licenciado bajo los términos de la licencia de código abierto **MIT**. Para más detalles, consulta el archivo [LICENSE](LICENSE).

---

<div align="center">
  <sub>Diseñado y desarrollado con pasión por <strong>Jorge Baeza Diaz</strong> · 2026</sub>
</div>

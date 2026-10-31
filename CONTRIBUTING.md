# Guía de Contribución — CineManager

¡Gracias por tu interés en contribuir a **CineManager**! Este documento establece las directrices técnicas, estándares de código y el flujo de trabajo requerido para colaborar en este proyecto.

---

## 🛠️ Requisitos del Entorno de Desarrollo

Para construir y probar el proyecto localmente, asegúrate de contar con las siguientes herramientas en tu entorno:

* **Compilador C++20:** GCC 11+, Clang 13+ o MSVC 2022 con soporte completo para C++20.
* **Sistema de Construcción:** CMake 3.20 o superior y Ninja (o Unix Makefiles).
* **Librerías de Desarrollo (Debian/Ubuntu):**
  ```bash
  sudo apt-get update && sudo apt-get install -y \
      build-essential \
      cmake \
      ninja-build \
      libsqlite3-dev \
      qt6-base-dev \
      sqlite3 \
      curl \
      git \
      valgrind
  ```

---

## 🚀 Flujo de Trabajo Local

### 1. Clonar el Repositorio
```bash
git clone https://github.com/jorgebd21/CineManager.git
cd CineManager
```

### 2. Inicializar la Base de Datos de Pruebas
```bash
mkdir -p data
sqlite3 data/cine.db < data/db_init.sql
```

### 3. Compilación Estándar
```bash
cmake -B build -S . -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j$(nproc)
```

### 4. Compilación con Sanitizadores (Recomendado)
Para verificar ausencia de accesos fuera de rango, *buffer overflows* o fugas de memoria:
```bash
# Compilar con AddressSanitizer (ASan) y UndefinedBehaviorSanitizer (UBSan)
./build.sh

# O ejecutar auditoría profunda con Valgrind
./build.sh --valgrind
```

---

## 🧪 Ejecución y Cobertura de Pruebas

Toda contribución que modifique la lógica del dominio, persistencia o controladores debe ir acompañada de sus respectivas pruebas unitarias o de integración.

### Lanzar la Suite GoogleTest
```bash
# Ejecutar directamente el ejecutable de pruebas
./build/bin/CineManagerTests

# O invocar a través de CTest
ctest --test-dir build --output-on-failure
```

> [!IMPORTANT]
> No se aceptará ninguna solicitud de extracción (Pull Request) si no supera con éxito los 32 casos de prueba automatizados y los tests de estrés concurrente (100 hilos simultáneos).

---

## 📐 Estándares de Estilo de Código

* **Estándar del Lenguaje:** C++20 estricto. Se fomenta el uso de `std::string_view`, semántica de movimiento (`std::move`), tipos RAII y smart pointers (`std::unique_ptr`, `std::shared_ptr`).
* **Formato:** Todo el código fuente debe respetar las convenciones de **Clang-Format** con sangría de 2 espacios y llaves en la misma línea.
* **Encabezados:** Uso estricto de `#pragma once` o directivas de guarda `#ifndef`.
* **Nombres:**
  * Clases y Structs: `PascalCase` (ej. `ReservaRepository`, `CineCardWidget`).
  * Métodos y Funciones: `camelCase` (ej. `obtenerCines()`, `crearReservasMultiples()`).
  * Variables miembro privadas: prefijo descriptivo o sufijo consistente.
  * Constantes y Enums: `UPPER_SNAKE_CASE` (ej. `CIENCIA_FICCION`, `ACCION`).

---

## 📝 Convención de Mensajes de Commit

Adoptamos la especificación [Conventional Commits](https://www.conventionalcommits.org/es/v1.0.0/) para mantener un historial trazable y automatizar el changelog:

```
<tipo>(<ámbito opcional>): <descripción concisa en modo imperativo>

[cuerpo explicativo opcional]

[referencias a issues opcionales]
```

### Tipos Permitidos:
* `feat`: Nueva funcionalidad para el usuario o cliente de la API.
* `fix`: Corrección de un fallo o error en el código.
* `docs`: Cambios exclusivos en la documentación técnica o comentarios.
* `refactor`: Refactorización de código que no altera la funcionalidad externa.
* `test`: Adición o modificación de pruebas unitarias/integración.
* `chore`: Tareas de mantenimiento, dependencias o configuración de build.

*Ejemplo:* `feat(server): añadir endpoint para consulta de aforo en tiempo real`

---

## 🔀 Ciclo de Vida de Pull Requests (PR)

1. **Crea una rama de trabajo:**
   ```bash
   git checkout -b feat/nombre-de-la-mejora
   ```
2. **Realiza tus cambios y verifica:**
   * El código compila sin advertencias (`-Wall`).
   * Pasa `./build/bin/CineManagerTests` al 100%.
   * No introduce fugas de memoria con `./build.sh --valgrind`.
3. **Publica tu rama y abre una Pull Request:**
   * Describe detalladamente el objetivo del cambio y los módulos afectados.
   * Vincula las incidencias (*Issues*) correspondientes si procede.
   * Espera la revisión de los mantenedores y la aprobación del pipeline de GitHub Actions CI.

---

## ⚖️ Código de Conducta

Al participar en este proyecto te comprometes a seguir las normas de convivencia y respeto estipuladas en nuestro [Código de Conducta](CODE_OF_CONDUCT.md).

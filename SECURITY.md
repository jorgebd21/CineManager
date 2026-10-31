# Política de Seguridad — CineManager

La seguridad y confiabilidad del software son pilares fundamentales en el desarrollo y mantenimiento de CineManager.

---

## 🛡️ Versiones Soportadas

Actualmente se proporciona soporte activo y parches de seguridad para las siguientes versiones:

| Versión | Estado de Soporte |
| :---: | :---: |
| `2.0.x` | ✅ Soportada activamente |
| `1.1.x` | ⚠️ Solo correcciones críticas de datos |
| `< 1.0` | ❌ No soportada |

---

## 🔒 Reporte de Vulnerabilidades

Si descubres una posible vulnerabilidad de seguridad en CineManager, te rogamos que **no** abras una incidencia pública en GitHub. En su lugar, sigue el protocolo de divulgación coordinada:

1. **Contacto Privado:** Envía un correo electrónico a los mantenedores del repositorio a través del perfil oficial de GitHub (`@jorgebd21`).
2. **Detalles del Reporte:** Incluye una descripción detallada del problema, pasos de reproducción, vectores de ataque potenciales y, si es posible, una prueba de concepto (PoC).
3. **Tiempo de Respuesta:** Nos comprometemos a acusar recibo de tu informe en un plazo máximo de **48 horas** y a proporcionar una evaluación técnica o parche preliminar en un plazo de **7 días hábiles**.
4. **Divulgación Responsable:** Una vez corregida la vulnerabilidad y desplegado el parche, se publicará una nota de seguridad con el reconocimiento correspondiente al investigador.

---

## 🔐 Principios de Seguridad Implementados en el Código

* **Prevención de Inyecciones SQL:** Todas las consultas en la capa de persistencia se ejecutan mediante sentencias preparadas fuertemente tipadas (`SqliteStatement`) con enlaces de parámetros seguros (`bindInt`, `bindText`, etc.).
* **Protección Criptográfica:** Las contraseñas de usuario no se almacenan nunca en texto claro; se protegen mediante resúmenes criptográficos SHA-256 (`core/src/utils/security.cpp`).
* **Saneamiento de Memoria:** El código se audita sistemáticamente con **AddressSanitizer (ASan)** y **UndefinedBehaviorSanitizer (UBSan)** para mitigar riesgos de corrupción de memoria, desbordamientos de buffer o condiciones de carrera en punteros.

# Evidencia de Simulación en Vivo: SmartPet + KernoDB

**Fecha:** 30-11-2026  
**Motor:** `kerno-server.exe` (`1.0.0-alpha.5`) corriendo en `http://127.0.0.1:8080`  
**Base de datos:** `smartpet-live-db` (almacenamiento LSM tree + WAL)

---

## 1. Resumen de la prueba

Se compiló e inició el servidor oficial de KernoDB (`kerno-server.exe`) y se ejecutó una batería de **7 pruebas funcionales** simulando el flujo de **SmartPet** (telemetría de sensores ESP32, comandos de operador, reportes de consumo, relaciones de trazabilidad, versionado, búsqueda full-text y borrado lógico).

---

## 2. Resultados obtenidos

| # | Prueba | Endpoint | Código HTTP | Resultado observado |
|---|---|---|---|---|
| 1 | **Health check del servidor** | `GET /v1/health` | `200 OK` | `{"status": "ok", "version": "1.0.0-alpha.5"}` |
| 2 | **Registro de lectura de sensor (peso bajo)** | `POST /v1/units` | `201 Created` | ID `01a22eea123075afaf10eb72b8ca8abf` (`revision: 1`, `clave: "peso"`, `valor: 15.0`, `origen: "ESP32"`) |
| 3 | **Registro de reporte de dispensado (`CMD;dispense;30`)** | `POST /v1/units` | `201 Created` | ID `01a22eea1233710fb9439e7a23e51a1a` (`revision: 1`, `ack: "COMPLETED"`, `valorAnterior: 15.0`, `valorNuevo: 45.0`) |
| 4 | **Trazabilidad mediante relación dirigida** | `POST /v1/relations` | `201 Created` | ID `01a22eea123571388f229763b8f1142c` (`type: "generado_por"`, vincula el reporte con la lectura de peso) |
| 5 | **Versionado inmutable (actualización)** | `PUT /v1/units/{id}` | `200 OK` | Mismo ID `01a22eea1233710fb9439e7a23e51a1a` avanzó a **`revision: 2`** |
| 6 | **Búsqueda Full-Text (BM25)** | `PUT /v1/types/reporte/fulltext` + `POST /v1/search` | `200 OK` | Indexación activada (`enabled: true`); búsqueda `"dispense"` devolvió **`2` coincidencias** |
| 7a | **Protección de integridad referencial** | `DELETE /v1/units/{lectura_id}` | `409 Conflict` | Rechazó borrar la lectura porque tiene la relación `generado_por` activa |
| 7b | **Borrado lógico (Tombstone)** | `DELETE /v1/units/{temp_id}` + `GET` | `204` → `200` | La unidad pasó a `lifecycle: "deleted"` y `payload: null` (sin destruir el registro histórico) |

---

## 3. Qué demuestra esta simulación frente al SQLite original

1. **Inmutabilidad y versionado real:** Al actualizar el reporte (`PUT`), KernoDB incrementó la revisión (`rev: 1` → `rev: 2`) en lugar de sobrescribir silenciosamente como SQLite.
2. **Integridad referencial:** KernoDB impidió eliminar una lectura de sensor (`409 Conflict`) mientras existía un reporte vinculado a ella (`generado_por`).
3. **Borrado lógico verificable:** Las unidades eliminadas quedan marcadas como `deleted` (`tombstone`), conservando la auditoría del sistema.
4. **Búsqueda indexada:** Se activó el índice BM25 sobre `reporte` y se recuperaron eventos por palabra clave (`"dispense"`).

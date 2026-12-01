import json
from datetime import datetime, timezone


def main() -> None:
    ts = datetime(2026, 11, 30, 23, 36, 21, tzinfo=timezone.utc).isoformat()
    hub_id = "esp32-hub-01"
    operator_id = "operator-panel-01"

    # 1. ESP32 Hub telemetry
    telemetry_frames = [
        "LECTURA;peso;42.5",
        "LECTURA;agua;100.0",
    ]
    print("=== ESP32 HUB TELEMETRY ===")
    lectura_units = []
    for idx, frame in enumerate(telemetry_frames, start=1):
        _, metric, raw_val = frame.split(";")
        unit_id = f"lectura-{metric}-{idx:03d}"
        payload = {
            "id": unit_id,
            "type": "lectura",
            "data": {
                "source": hub_id,
                "metric": metric,
                "value": float(raw_val),
                "unit": "g" if metric == "peso" else "%",
                "raw_frame": frame,
                "timestamp": ts,
            },
        }
        lectura_units.append(payload)
        print(f"FRAME: {frame}")
        print(f"POST /v1/units -> {json.dumps(payload)}")

    # 2. Operator command & ACK lifecycle
    cmd_frame = "CMD;dispense;30"
    ack_progress = "ACK;dispense;IN_PROGRESS"
    ack_completed = "ACK;dispense;COMPLETED"

    print("\n=== OPERATOR COMMAND & ACK LIFECYCLE ===")
    print(f"OPERATOR -> {cmd_frame}")
    print(f"ESP32 HUB -> {ack_progress}")
    print(f"ESP32 HUB -> {ack_completed}")

    reporte_unit = {
        "id": "reporte-dispense-001",
        "type": "reporte",
        "data": {
            "source": hub_id,
            "operator": operator_id,
            "command": cmd_frame,
            "acks": [ack_progress, ack_completed],
            "action": "dispense",
            "grams": 30.0,
            "status": "COMPLETED",
            "peso_before": 42.5,
            "peso_after": 72.5,
            "timestamp": ts,
        },
    }
    print(f"POST /v1/units -> {json.dumps(reporte_unit)}")

    # 3. Relations (generado_por)
    print("\n=== KERNODB RELATIONS ===")
    relations = [
        {
            "from": lectura_units[0]["id"],
            "to": hub_id,
            "type": "generado_por",
        },
        {
            "from": lectura_units[1]["id"],
            "to": hub_id,
            "type": "generado_por",
        },
        {
            "from": reporte_unit["id"],
            "to": hub_id,
            "type": "generado_por",
        },
    ]
    for rel in relations:
        print(f"POST /v1/relations -> {json.dumps(rel)}")


if __name__ == "__main__":
    main()

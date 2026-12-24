import tomllib
import sys
from pathlib import Path
from typing import Any
import ipaddress
import json

SENSOR_NAMES = ("am2315c", "veml7700")

NODE_SECTION = "node"
MQTT_SECTION = "mqtt"
BROTE_SECTION = "brote"

REQUIRED_SECTIONS = (NODE_SECTION, MQTT_SECTION, BROTE_SECTION)

ID_RANGE = (0, 65535)
PORT_RANGE = (0, 65535)
PERIOD_RANGE = (1000, 360000)
I2C_ADDR_RANGE = (0x08, 0x77) # 7-bit I2C addresses

def c_str(value: str) -> str:
    return json.dumps(value, ensure_ascii=False)

def check_sensors(cfg: dict[str, Any]) -> None:
    ids = set()
    for s in cfg.setdefault("sensor", []):
        kind = s.get("type")
        if kind not in SENSOR_NAMES:
            sys.exit(f"[[sensor]] unknown type: {kind!r}")
        check_int(kind, s, "id", ID_RANGE)
        check_int(kind, s, "period_ms", PERIOD_RANGE)
        check_int(kind, s, "addr", I2C_ADDR_RANGE)

        if s["id"] in ids:
            sys.exit(f"[{kind}] duplicated id: {s['id']}")
        ids.add(s["id"])

def check_ip(section: str,
             table: dict[str, str],
             key: str) -> None:
    check_str(section, table, key)
    try:
        ipaddress.IPv4Address(table[key])
    except ValueError:
        sys.exit(f"[{section}] {key}={table[key]!r}: invalid IPv4 addr")

def check_str(section: str,
              table: dict[str, str],
              key: str) -> None:
    value = table.get(key)
    if not isinstance(value, str) or not value:
        sys.exit(f"[{section}] {key}={value!r}: expected non-empty string")

def check_int(section: str,
              table: dict[str, int],
              key: str,
              range: tuple[int, int]) -> None:
    value = table.get(key)
    lo, hi = range
    if type(value) is not int or not lo <= value <= hi:
        sys.exit(f"[{section}] {key}={value!r}: expected int in [{lo}, {hi}]")

def check_required_sections(cfg: dict[str, Any]) -> None:
    for name in REQUIRED_SECTIONS:
        if name not in cfg:
            sys.exit(f"missing section: [{name}]")

def validate(cfg: dict[str, Any]) -> None:
    check_required_sections(cfg)

    node = cfg[NODE_SECTION]
    mqtt = cfg[MQTT_SECTION]
    brote = cfg[BROTE_SECTION]

    check_int(NODE_SECTION, node, "id", ID_RANGE)
    check_str(NODE_SECTION, node, "name")
    check_ip(NODE_SECTION, node, "ip")
    check_ip(NODE_SECTION, node, "submask")
    check_ip(NODE_SECTION, node, "gw")

    check_ip(MQTT_SECTION, mqtt, "ip")
    check_int(MQTT_SECTION, mqtt, "port", PORT_RANGE)
    check_str(MQTT_SECTION, mqtt, "root")
    check_str(MQTT_SECTION, mqtt, "family")

    check_ip(BROTE_SECTION, brote, "ip")
    for key in ("data_port", "log_port", "listen_port"):
        check_int(BROTE_SECTION, brote, key, PORT_RANGE)

    check_sensors(cfg)

def render(cfg: dict[str, Any], source: Path) -> str:
    node = cfg[NODE_SECTION]
    mqtt = cfg[MQTT_SECTION]
    brote = cfg[BROTE_SECTION]

    out = [
        f"/* Generated from {source}. Do not edit. */",
        "#ifndef NODE_CFG_H_",
        "#define NODE_CFG_H_",
        "",
        "#include <stdint.h>",
        "",
        f"#define NODE_ID   {node['id']}",
        f"#define NODE_NAME {c_str(node['name'])}",
        f"#define NODE_IP {c_str(node['ip'])}",
        f"#define NODE_SUBMASK {c_str(node['submask'])}",
        f"#define NODE_GW {c_str(node['gw'])}",
        "",
        f"#define MQTT_IP {c_str(mqtt['ip'])}",
        f"#define MQTT_PORT {mqtt['port']}",
        f"#define MQTT_ROOT {c_str(mqtt['root'])}",
        f"#define MQTT_FAMILY {c_str(mqtt['family'])}",
        "",
        f"#define BROTE_IP          {c_str(brote['ip'])}",
        f"#define BROTE_DATA_PORT   {brote['data_port']}",
        f"#define BROTE_LOG_PORT    {brote['log_port']}",
        f"#define BROTE_LISTEN_PORT {brote['listen_port']}",
        "",
        "struct sensor_cfg {",
        "\tuint16_t id;",
        "\tuint8_t  addr;",
        "\tuint32_t period_ms;",
        "};",
        "",
        f"#define SENSOR_TYPES {len(SENSOR_NAMES)}",
    ]

    for kind in SENSOR_NAMES:
        name = kind.upper()
        sensors = [s for s in cfg["sensor"] if s["type"] == kind]
        out += ["",
                f"#define {name}_TYPENAME {c_str(name)}",
                f"#define {name}_COUNT {len(sensors)}"]
        if sensors:
            out.append(f"static const struct sensor_cfg {kind}_cfgs[] = {{")
            out += [f"\t{{ .id = {s['id']}, .addr = 0x{s['addr']:02X}, "
                    f".period_ms = {s['period_ms']} }},"
                    for s in sensors]
            out.append("};")
    out += ["", f"#define SENSOR_COUNT {len(cfg['sensor'])}", "",
            "#endif /* NODE_CFG_H_ */", ""]
    return "\n".join(out)


def load(path: Path) -> dict[str, Any]:
    try:
        with open(path, "rb") as f:
            return tomllib.load(f)
    except (OSError, tomllib.TOMLDecodeError) as e:
        sys.exit(f"{path}: {e}")

def main() -> None:
    if len(sys.argv) != 3:
        sys.exit(f"usage: {sys.argv[0]} CONFIG.toml OUTPUT.h")

    #print(f" ### Generating node config ({sys.argv[2]}) from {sys.argv[1]} ###")

    source, target = Path(sys.argv[1]), Path(sys.argv[2])
    cfg = load(source)
    validate(cfg)

    text = render(cfg, source.name)
    
    # No toques el fichero si no ha cambiado nada
    if target.exists() and target.read_text(encoding="utf-8") == text:
        return
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text(text, encoding="utf-8")

if __name__ == '__main__':
    main()

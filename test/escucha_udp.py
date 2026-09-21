#!/usr/bin/env python3
"""
Escucha mensajes UDP por el puerto 12345 y desempaqueta la cabecera
y el cuerpo según el tipo de mensaje: light_sample (VEML7700),
hum_temp_sample (AM2315C) o node_start (sin cuerpo).
"""

import socket
import struct
from dataclasses import dataclass

# Cabecera (big-endian, sin padding):
#   B -> uint8  msg_id
#   B -> uint8  syn
#   H -> uint16 node_id
#   H -> uint16 body_len
#   H -> uint16 version
FORMATO_HDR = "!BBHHH"
TAMANO_HDR = struct.calcsize(FORMATO_HDR)  # 10 bytes

MSG_MAX_NODENAME_LEN  = 20 # Debe coincidir con msg_api.h
MSG_MAX_MODELNAME_LEN = 20 # Debe coincidir con msg_api.h

# Cuerpos por tipo de mensaje
FORMATO_LIGHT_SAMPLE = "!HfffHHHB"   # sid, lx, wh, res, raw_lx, raw_wh, it, gain
FORMATO_HUM_TEMP     = "!Hff"        # sid, hum, temp
FORMATO_SENSOR_ITEM  = "!HI"         # sid, period_ms

MSG_TYPE_LIGHT_SAMPLE = 0
MSG_TYPE_HUM_TEMP     = 1
MSG_TYPE_NODE_CONFIG  = 64
MSG_TYPE_NODE_START   = 128

PUERTO = 12345
BUFFER_SIZE = 1024


@dataclass(frozen=True)
class Cabecera:
    msg_id: int
    syn: int
    node_id: int
    body_len: int
    version: int


def parsear_cabecera(data: bytes) -> Cabecera:
    campos = struct.unpack(FORMATO_HDR, data[:TAMANO_HDR])
    return Cabecera(*campos)


def imprimir_light_sample(body: bytes) -> None:
    sid, lx, wh, res, raw_lx, raw_wh, it, gain = struct.unpack(
        FORMATO_LIGHT_SAMPLE, body[:struct.calcsize(FORMATO_LIGHT_SAMPLE)]
    )
    print(f"   sid     = {sid}")
    print(f"   lx      = {lx:.4f}")
    print(f"   wh      = {wh:.4f}")
    print(f"   res     = {res:.6f}")
    print(f"   raw_lx  = {raw_lx}")
    print(f"   raw_wh  = {raw_wh}")
    print(f"   it      = {it}")
    print(f"   gain    = {gain}")

def imprimir_hum_temp(body: bytes) -> None:
    sid, hum, temp = struct.unpack(
        FORMATO_HUM_TEMP, body[:struct.calcsize(FORMATO_HUM_TEMP)]
    )
    print(f"   sid     = {sid}")
    print(f"   hum     = {hum:.2f} %")
    print(f"   temp    = {temp:.2f} °C")

def imprimir_node_config(body: bytes) -> None:
    off = 0
    
    # node_id
    (node_id,) = struct.unpack_from("!H", body, off)
    off += struct.calcsize("!H")

    # node_name: cadena terminada en \0 acotada a MSG_MAX_NODENAME_LEN
    fin_nombre = body.find(b"\0", off, off + MSG_MAX_NODENAME_LEN)
    if fin_nombre == -1:
        print(f"   [error] nombre d enodo sin terminador en offset {off}")
        return
    node_name = body[off:fin_nombre].decode("ascii")
    off = fin_nombre + 1

    print(f"   node_id = {node_id}")
    print(f"   node_name = {node_name}")

    while off < len(body):
        # nombre: cadena terminada en \0 acotada a MSG_MAX_MODELNAME_LEN
        fin_modelo = body.find(b"\0", off, off + MSG_MAX_MODELNAME_LEN)
        if fin_modelo == -1:
            print(f"   [error] nombre de tipo sin terminador en offset {off}")
            return

        modelo = body[off:fin_modelo].decode("ascii")
        off = fin_modelo + 1 # saltar el \0

        (count, ) = struct.unpack_from("!B", body, off)
        off += struct.calcsize("!B")

        print(f"   modelo = {modelo}")
        print(f"   count  = {count}")

        for _ in range(count):
            sid, period_ms = struct.unpack_from(FORMATO_SENSOR_ITEM, body, off)
            off += struct.calcsize(FORMATO_SENSOR_ITEM)
            print(f"      sid = {sid}, periodo = {period_ms} ms")

def imprimir_node_start(body: bytes) -> None:
    print("   (sin cuerpo)")


def procesar_mensaje(hdr: Cabecera, body: bytes, addr) -> None:
    def imprimir_cabecera():
        print(f"   msg_id    = {hdr.msg_id}")
        print(f"   syn       = {hdr.syn}")
        print(f"   node_id   = {hdr.node_id}")
        print(f"   body_len  = {hdr.body_len}")
        print(f"   version   = {hdr.version}")

    print(f"Paquete recibido de {addr}")

    match hdr.msg_id:
        case msg_type if msg_type == MSG_TYPE_LIGHT_SAMPLE:
            print("Muestra de luz (VEML7700")
            imprimir_cabecera()
            imprimir_light_sample(body)
        case msg_type if msg_type == MSG_TYPE_HUM_TEMP:
            print("Muestra de temp + hum (AM2315C")
            imprimir_cabecera()
            imprimir_hum_temp(body)
        case msg_type if msg_type == MSG_TYPE_NODE_CONFIG:
            print("Node config")
            imprimir_cabecera()
            imprimir_node_config(body)
        case msg_type if msg_type == MSG_TYPE_NODE_START:
            print("Nodo arrancado")
            imprimir_cabecera()
            imprimir_node_start(body)
        case _:
            print(f"   ¡Tipo de mensaje desconocido! ({hdr.msg_id})")

    print("")


def main():
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind(("0.0.0.0", PUERTO))

    print(f"Escuchando mensajes UDP en el puerto {PUERTO}...")
    print(f"Tamaño de cabecera: {TAMANO_HDR} bytes\n")

    try:
        while True:
            data, addr = sock.recvfrom(BUFFER_SIZE)

            if len(data) < TAMANO_HDR:
                print(f"Paquete corto de {addr}: {len(data)} bytes "
                      f"(esperaba al menos {TAMANO_HDR} de cabecera). "
                      f"Lo ignoro.")
                continue

            hdr = parsear_cabecera(data)
            body = data[TAMANO_HDR:TAMANO_HDR + hdr.body_len]

            if len(body) < hdr.body_len:
                print(f"Cuerpo incompleto de {addr}: {len(body)} bytes "
                      f"(la cabecera anunciaba {hdr.body_len}). Lo ignoro.")
                continue

            print(data.hex(' '))
            procesar_mensaje(hdr, body, addr)

    except KeyboardInterrupt:
        print("\n🛑 Echa el freno, madaleno")
    finally:
        sock.close()


if __name__ == "__main__":
    main()

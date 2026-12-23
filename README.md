# Nodo para el proyecto brote

# Instrucciones

Es necesario tener instalado el entorno ESP8266-RTOS-SDK con las instrucciones
de su [página web](https://docs.espressif.com/projects/esp8266-rtos-sdk/en/latest/get-started/linux-setup.html).

Para utilizar Eclipse, se tendrá que seguir también sus [instrucciones](https://docs.espressif.com/projects/esp8266-rtos-sdk/en/latest/get-started/eclipse-setup.html) y, además, añadir lo siguiente en `C/C++ Build > Environment`:
1. Variable `VIRTUAL_ENV` con el valor `/home/user/esp/.venv` o la ruta a donde sea que tiene esp-idf el entorno virtual
2. Variable `PATH`, además de la ruta al ESP8266-RTOS-SDK, añadirle también `/home/user/esp/.venv/bin` o la ruta al entorno virtual.

# credentials.mk

En el directorio raíz tiene que haber un fichero `credentials.mk` donde se definan los siguientes símbolos:
- `WIFI_SSID`: SSID de la WIFI a la que se conectará el nodo.
- `WIFI_PASS`: Contraseña de dicha WIFI.
- `MQTT_USER`: Usuario de MQTT
- `MQTT_PASS`: Contraseña de MQTT

# Menuconfig

En el menú de configuración hay tres componentes a configurar:
- `BROTE_NODO`
- `VEML7700`
- `AM2315C`


Para acceder al menú: `make menuconfig`


# Generar la configuración

!!! En proceso

En un fichero de configuración `.toml`, se guardará la configuración como en
el fichero `example_config.toml`. Luego, se ejecutará el script que genera la
configuración:
```python
# Desde el directorio raíz del proyecto:
python3 scripts/gen_nodeconfig.py CONFIG.toml SALIDA.h
```

Esto generará el fichero `SALIDA.h` 
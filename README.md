
# FTS: File Transfer Server

![Lenguaje](https://shields.io)
![Plataforma](https://shields.io)
![Concurrencia](https://shields.io)

Servidor concurrente multihilo para transferencia de archivos, escrito en lenguaje **C** para entornos **Linux**.

El proyecto está diseñado bajo una arquitectura modular con manejo propio de códigos de error y optimizaciones a nivel de sistema operativo para maximizar el rendimiento en redes locales.

## Características Técnicas

* **Concurrencia:** Implementación mediante hilos POSIX (`pthread`) ejecutados de forma desacoplada (`pthread_detach`).
* **Optimización de red:** Uso de `sendfile` (*zero-copy*), `read` y `write` combinados con opciones de socket (`TCP_CORK`, `SO_SNDBUF` y `SO_RCVBUF`).
* **Gestión de memoria:** Paginación personalizada configurada en bloques de **8 MB**.
* **Estabilidad:** Manejo controlado de señales del sistema para evitar cierres abruptos y asegurar la liberación de recursos.
* **Arquitectura modular:** Separación clara de responsabilidades y sistema propio de códigos de error.

## Arquitectura del Proyecto

El código fuente está organizado de forma modular para separar la lógica de red, el flujo de transferencia y el control de fallos:

```text
fts/
├── main.c           # Orquestador principal y gestión de modos (-S / -C)
├── red.c / .h       # Inicialización de sockets, buffers (SO_SNDBUF/RCVBUF) y TCP_CORK
├── transfer.c / .h  # Lógica de envío/recepción (sendfile, read/write) y paginación (8 MB)
├── error.c / .h     # Sistema propio de manejo y reporte de códigos de error
└── Makefile         # Automatización de compilación y enlazado (-lpthread)
```

## Compilación

El proyecto incluye un `Makefile` configurado con las banderas de compilación, advertencias de error y el enlazado necesario con la librería `-lpthread`.

Para compilar, simplemente ejecuta en la raíz del proyecto:

```bash
make
```

## Uso

El binario generado (`fts`) funciona tanto en modo servidor como en modo cliente mediante banderas en la línea de comandos. No es necesario especificar puertos, ya que la conexión se establece automáticamente por el puerto **6000**.

### 1. Iniciar el Servidor

Ejecuta el siguiente comando para poner el servidor a la escucha:

```bash
./fts -S
```

### 2. Ejecutar el Cliente

El cliente permite subir (`upload`) o descargar (`download`) archivos hacia o desde el servidor.

**Sintaxis general:**
```bash
./fts -C [-u | -d] <IP-servidor> <filename> [ruta-destino]
```

**Parámetros:**
* `-C`: Inicia el programa en modo cliente.
* `-u`: Activa la opción **UPLOAD** (subir un archivo al servidor).
* `-d`: Activa la opción **DOWNLOAD** (descargar un archivo desde el servidor).
* `<IP-servidor>`: Dirección IP del equipo donde corre el servidor (obligatorio).
* `<filename>`: Nombre o ruta completa del archivo a transferir (obligatorio).
* `[ruta-destino]`: Ruta donde se guardará el archivo transferido (opcional).

**Ejemplos:**

Subir un archivo al servidor:
```bash
./fts -C -u 192.168.1.10 documento.pdf /home/usuario/servidor_archivos/
```

Descargar un archivo desde el servidor:
```bash
./fts -C -d 192.168.1.10 respaldo.zip
```

## Limitaciones y Notas de Seguridad

* **Entorno de uso:** Diseñado para redes locales (LAN) con una capacidad estimada de hasta **10 clientes simultáneos**.
* **Red:** Asegúrate de que el puerto **6000/TCP** no esté bloqueado por el firewall local (como `ufw` o `iptables`).
* **Seguridad:** Este software no cuenta con cifrado de datos ni mecanismos avanzados de autenticación. No se recomienda su exposición directa a internet.

## Estado y Hoja de Ruta

Versión funcional estable en redes locales. Próximas mejoras planificadas:
* Configuración dinámica de puerto y número máximo de hilos mediante argumentos.
* Implementación de cifrado en tránsito (TLS/OpenSSL).
* Soporte para transferencia recursiva de directorios.



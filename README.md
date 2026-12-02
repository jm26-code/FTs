                      -- SERVIDOR CONCURRENTE MULTIHILO ---
FTs: FIle Transfer Server.
Programa de taransferencia de archivos escrito en lenguaje 'C' para Linuux. 
Su funcionamiento es bastante básico. Veamos...

Use: ./fts -S, para correr el servidor.

Para el cliente se debe usar:
Comando: ./fts -C -u IP-servidor <filename> <ruta-destino> ó
Comando: ./fts -C -d IP-servidor <filename> <ruta-destino>.

Lo anterior corresponde a:
./fts, nombre del ejecutable.
La bandera -C, argumento numero 2: para correr el cliente.
Y la bandera -u, argumento numero 3: para activar la opcion UPLOAD (subir archivo), en el cliente.
La bandera -d: para activar la opcion DOWNLOAD (descargar o bajar).

Esto, debe ir obligatoriamente acompañado de <IP-server> (ip del servidor) y <filename> (nombre o ruta completa del archivo que se va a subir o bajar  del servidor segun se la operacion de transferencia que se elija).
El ultimo argumento '<ruta-destino>' es opcional, y corresponde a la ruta destino en la cual se va a alojar el archivo en cuestion.

Nota:
Éste es un programa de servidor hecho para correr en local con aproximadamente 10 clientes simultaneos. Notiene implementaciones sofisticadas de seguridad ni encriptacion de la informacion que se envia o recibe.
Todavia es sujeto de pruebas y mejoras que se iran implementando en el tiempo. 

Hace uso de las llamada al sistema sendfile, read y write con sus respectivas optimizaciones de transferencia: SNDBUF, CORK; para el envia y RCVBUF para el que recibe. Con una paginacion de memoria personalizada de 8 Mega Bytes.
Se implementaron hilos posix PTHREADs, desacoplados pthread_detach, arquitectura modular con su propia implementacion de codigo de errores que espero, iré mejorando.

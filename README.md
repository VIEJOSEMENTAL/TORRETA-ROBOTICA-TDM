# Control de tres servos

Proyecto para un PIC18F4550 a 20 MHz. Los servos de la izquierda hacen barridos continuos. El pulsador en RB2 inicia el ciclo de 0° a 90° y de regreso a 0° del servo conectado a RC0.

## Simular en Proteus

Abre `proteus/Tres servos.pdsprj`. El proyecto espera el archivo `TresServos.hex` en la misma carpeta. Pulsa Ejecutar y acciona el pulsador. Si usas su punto rojo, haz otro clic para liberarlo antes de iniciar un ciclo nuevo.

## Compilar con MPLAB XC8

1. Crea un proyecto con el dispositivo PIC18F4550 y selecciona MPLAB XC8.
2. Agrega `src/main.c` y `src/lcd.c` en Source Files. Conserva `src/lcd.h` en la misma carpeta que esos archivos.
3. Compila el proyecto. Para usar el resultado en Proteus, selecciona el nuevo HEX en el campo **Program File** del PIC.

`lcd.c` y `lcd.h` contienen el controlador de la pantalla LCD en modo de cuatro bits. El código usa el encabezado `xc.h` de XC8 y el paquete de dispositivos del PIC18F4550. El controlador LCD está incluido en el repositorio.

## Publicar en GitHub

Descomprime el ZIP y sube el contenido de la carpeta al repositorio. En GitHub puedes hacerlo con **Add file → Upload files**.

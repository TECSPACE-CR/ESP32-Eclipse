# ECLIPSE

Firmware y herramientas para las placas ESP32 de **ECLIPSE** (Equipo Calibrado de Localización Inteligente para Situaciones de Emergencia). Proyecto multidisciplinario de TECSPACE, desarrollado por estudiantes del Tecnológico de Costa Rica y de la Universidad de Costa Rica.

## El proyecto

Centroamérica tiene una alta actividad sísmica y, tras un colapso estructural, localizar con rapidez a las víctimas atrapadas es una de las principales limitaciones de los equipos de búsqueda y rescate. El tiempo es decisivo, ya que la probabilidad de sobrevivir puede caer del 80 % al 30 % si la víctima no se localiza en las primeras 24 horas, mientras los escombros, las vías bloqueadas y las comunicaciones caídas dificultan el acceso a la zona.

ECLIPSE responde con un sistema dual formado por un enjambre de drones (UAV) y un rover terrestre autónomo. Los drones exploran la zona desde el aire con cámaras térmicas y RGB, y el rover entra en espacios confinados con sensores de CO₂ y algoritmos SLAM. Ambos envían sus detecciones con coordenadas GPS a una estación de tierra, donde se integran en un sistema de información geográfica para orientar la búsqueda.

## Contenido actual: captura de dataset

El primer módulo del repositorio permite armar el dataset de imágenes para entrenar el modelo de detección (FOMO, en Edge Impulse) con la cámara de la **GOOUUU ESP32-S3-CAM**. La placa toma la foto y la envía por el mismo cable USB con el que se programa, sin tarjeta SD ni WiFi.

| Componente | Qué hace |
| --- | --- |
| `src/main.cpp` | Firmware de la ESP32-S3-CAM. Inicializa la cámara y, cada vez que recibe el comando `s` por serial, envía una foto JPEG |
| `captura_dataset.py` | Script de la PC. Pide las fotos a la placa y las guarda numeradas en `dataset/` |
| `platformio.ini` | Configuración de la placa: USB CDC nativo, PSRAM OPI y tabla de particiones `huge_app.csv` |

Resolución: VGA (640 × 480) si la placa detecta PSRAM, QVGA (320 × 240) si no la detecta.

### Protocolo serial

Por cada comando `s`, la placa responde:

```
IMG_START
SIZE:<bytes>
<datos JPEG, exactamente <bytes> bytes>
IMG_END
```

Si algo falla, envía `ERROR_CAPTURE` o `ERROR_CAMERA_INIT`. Al terminar la inicialización envía `READY`.

## Cómo usarlo

**Requisitos:** VS Code con la extensión PlatformIO, Python 3 y una GOOUUU ESP32-S3-CAM conectada por USB.

1. Compilar y cargar el firmware:

   ```bash
   cd captura-dataset-platformio
   pio run -t upload
   ```

2. Instalar la dependencia del script (una sola vez):

   ```bash
   pip install pyserial
   ```

3. Ajustar `PUERTO` en `captura_dataset.py` (por ejemplo `COM4` en Windows o `/dev/ttyACM0` en Linux) y ejecutar:

   ```bash
   python captura_dataset.py
   ```

4. Presionar Enter para tomar cada foto y escribir `q` para salir. Conviene mover el objeto o la cámara entre tomas para dar variedad al dataset.

Las imágenes quedan en `dataset/img_0000.jpg`, `img_0001.jpg`, etc. Si la carpeta ya tiene fotos, la numeración continúa desde la última.

> El firmware espera a que se abra el puerto serial antes de iniciar la cámara. Con el USB nativo del ESP32-S3 la señal `READY` a veces no llega al conectar, y el script continúa de todas formas.

## Estructura

```
captura-dataset-platformio/
├── src/main.cpp           Firmware de captura para la ESP32-S3-CAM
├── captura_dataset.py     Receptor de imágenes en la PC
├── platformio.ini         Configuración de PlatformIO
└── dataset/               Imágenes capturadas (no se suben al repositorio)
```

## Próximos pasos

- [ ] Etiquetar el dataset y entrenar el modelo FOMO en Edge Impulse
- [ ] Desplegar el modelo en la ESP32-S3-CAM para detección en tiempo real
- [ ] Firmware de comunicación entre dron y rover por ESP-NOW
- [ ] Validación mutua de posición con los GPS NEO-M8N de ambos vehículos

## Contacto

- Instagram: [@eclipse_tecspace](https://www.instagram.com/eclipse_tecspace)
- Correo: [core.tspace@gmail.com](mailto:core.tspace@gmail.com)

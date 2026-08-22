"""
Recibe fotos de la GOOUUU ESP32-S3-CAM por cable USB y las guarda
como archivos JPEG en una carpeta local, listas para subir a
Edge Impulse.

Requisitos (instalar una sola vez):
    pip install pyserial

Uso:
    1. Sube el sketch captura_dataset_goouuu_s3cam.ino a tu placa
    2. Conecta el cable USB (el mismo que usas para programar)
    3. Ajusta la variable PUERTO mas abajo con el puerto correcto
       - Windows: algo como "COM5"
       - Mac/Linux: algo como "/dev/cu.usbserial-0001" o "/dev/ttyUSB0"
       (En Arduino IDE, Herramientas > Puerto te dice cual es)
    4. Corre este script: python captura_dataset.py
    5. Presiona Enter cada vez que quieras tomar una foto.
       Mueve el objeto/camara entre cada toma para variedad.
    6. Escribe 'q' + Enter para salir.
"""

import serial
import os
import time

# ============================================
# AJUSTA ESTO
# ============================================
PUERTO = "COM12"         # Puerto de tu ESP32-S3-CAM
BAUDRATE = 115200
CARPETA_SALIDA = "dataset"

def conectar():
    print(f"Conectando a {PUERTO}...")
    ser = serial.Serial(PUERTO, BAUDRATE, timeout=5)
    time.sleep(2)  # espera a que la placa reinicie tras abrir el puerto

    # Intenta ver si la placa reinicio y manda READY. En ESP32-S3 con USB
    # nativo esto a veces NO ocurre al abrir el puerto (a diferencia de
    # placas con chip USB-serial externo como CH340), asi que si no llega
    # nada en unos segundos, asumimos que la placa ya estaba corriendo
    # desde antes y seguimos de todas formas - el comando 's' deberia
    # funcionar igual.
    print("Esperando que la camara este lista...")
    inicio = time.time()
    recibio_ready = False
    while time.time() - inicio < 6:
        linea = ser.readline().decode(errors="ignore").strip()
        if linea == "READY":
            print("Camara lista (senal READY recibida).")
            recibio_ready = True
            break
        if linea.startswith("ERROR"):
            raise RuntimeError(f"La placa reporto un error: {linea}")

    if not recibio_ready:
        print("No se recibio READY, pero puede que la placa ya este lista")
        print("desde antes (normal en ESP32-S3). Continuando de todas formas...")

    ser.reset_input_buffer()
    return ser


def contar_imagenes_existentes(carpeta):
    if not os.path.exists(carpeta):
        os.makedirs(carpeta)
        return 0
    archivos = [f for f in os.listdir(carpeta) if f.startswith("img_") and f.endswith(".jpg")]
    return len(archivos)


def tomar_foto(ser, indice, carpeta):
    ser.reset_input_buffer()
    ser.write(b's')

    # Espera IMG_START
    linea = ser.readline().decode(errors="ignore").strip()
    if linea != "IMG_START":
        print(f"  Respuesta inesperada: '{linea}' (reintenta)")
        return False

    # Lee la linea SIZE:<bytes>
    linea = ser.readline().decode(errors="ignore").strip()
    if not linea.startswith("SIZE:"):
        print(f"  No se recibio SIZE correctamente: '{linea}'")
        return False
    tam = int(linea.split(":")[1])

    # Lee exactamente 'tam' bytes de datos JPEG
    datos = ser.read(tam)
    if len(datos) != tam:
        print(f"  ERROR: se esperaban {tam} bytes, llegaron {len(datos)}")
        return False

    # Consume el salto de linea y el IMG_END que siguen
    ser.readline()
    fin = ser.readline().decode(errors="ignore").strip()
    if fin != "IMG_END":
        print(f"  Advertencia: no se encontro IMG_END limpio ('{fin}'), la imagen puede estar bien igual")

    nombre = os.path.join(carpeta, f"img_{indice:04d}.jpg")
    with open(nombre, "wb") as f:
        f.write(datos)

    print(f"  Guardada: {nombre} ({tam} bytes)")
    return True


def main():
    ser = conectar()
    contador = contar_imagenes_existentes(CARPETA_SALIDA)
    print(f"Imagenes existentes en '{CARPETA_SALIDA}': {contador}")
    print()
    print("Presiona Enter para tomar una foto. Escribe 'q' + Enter para salir.")
    print()

    while True:
        entrada = input(f"[{contador} fotos] Enter=capturar, q=salir: ").strip().lower()
        if entrada == "q":
            break

        exito = tomar_foto(ser, contador, CARPETA_SALIDA)
        if exito:
            contador += 1

    ser.close()
    print(f"\nListo. Total de fotos capturadas en esta sesion, carpeta '{CARPETA_SALIDA}'.")


if __name__ == "__main__":
    main()

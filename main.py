import urllib.request
import json
import serial
import time

SERIAL_PORT = 'COM3' 
BAUD_RATE = 115200

try:
    ser = serial.Serial(SERIAL_PORT, BAUD_RATE)
    print(f"Підключено до плати на порту {SERIAL_PORT}")
except Exception as e:
    print(f"Помилка підключення до COM-порту: {e}")
    exit()

print("Зчитуємо дані з веб-сервера Libre Hardware Monitor...")

def find_temperature(node, target_names, found_temps):
    if "°C" in str(node.get("Value", "")):
        name = node.get("Text", "").upper()
        val_str = str(node.get("Value")).replace(" °C", "").replace(",", ".")
        
        for target in target_names:
            if target in name and target not in found_temps:
                try:
                    found_temps[target] = int(float(val_str))
                except:
                    pass

    for child in node.get("Children", []):
        find_temperature(child, target_names, found_temps)

while True:
    try:
        url = "http://localhost:8085/data.json"
        response = urllib.request.urlopen(url)
        data = json.loads(response.read().decode('utf-8'))
        
        found = {}
        find_temperature(data, ['GPU', 'CPU CORE', 'CPU PACKAGE'], found)
        
        cpu_temp = found.get('CPU CORE', found.get('CPU PACKAGE', 0))
        gpu_temp = found.get('GPU', 0)

        data_string = f"CPU:{cpu_temp}|GPU:{gpu_temp}\n"
        ser.write(data_string.encode('utf-8'))
        
        print(f"Відправлено: {data_string.strip()}")
        
    except Exception as e:
        print(f"Не вдалося отримати дані. Помилка: {e}")
        
    time.sleep(2)
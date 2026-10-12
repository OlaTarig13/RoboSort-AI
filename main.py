import cv2
import serial
import time
from ultralytics import YOLO

# --- Load YOLO AI Model ---
try:
    yolo_model = YOLO("best.pt")
    print("[OK] YOLO model loaded successfully.")
except Exception as e:
    print(f"[ERROR] Failed to load YOLO model: {e}")
    exit()

# --- Setup Arduino Serial Connection ---
arduino_port = "COM6"  # CHANGE THIS TO YOUR ACTUAL ARDUINO COM PORT
try:
    arduino = serial.Serial(port=arduino_port, baudrate=9600, timeout=1)
    time.sleep(2)  # Wait 2 seconds for connection stability
    print("[OK] Arduino connected successfully.")
except Exception as e:
    print(f"[ERROR] Could not find Arduino on {arduino_port}. Check connection/port number.")
    exit()


# --- Setup Camera Device ---
def get_working_camera():
    # Iterate through common camera index ports to find the active feed
    for index in [1, 2, 0, 3]:
        cap = cv2.VideoCapture(index)
        if cap.isOpened():
            success, frame = cap.read()
            if success:
                print(f"[OK] Camera index [{index}] connected successfully!")
                return cap
            cap.release()
    return None


cap = get_working_camera()
if cap is None or not cap.isOpened():
    print("[ERROR] Failed to open DroidCam or integrated camera.")
    exit()
    

print("[INFO] RoboSort system is fully running and waiting for sensor...")

# --- Main System Loop ---
try:
    while True:
        ret, frame = cap.read()

        # Check if Arduino sent any communication trigger via Serial
        if arduino.in_waiting > 0:
            incoming_data = arduino.readline().decode('utf-8', errors='ignore').strip()

            # Triggered when waste is detected and stabilized by the ultrasonic sensor
            if incoming_data == "CAPTURE":
                print("\n[SENSOR]: Trash detected and stable! Capturing image...")

                if ret:
                    image_name = "live_trash.jpg"
                    cv2.imwrite(image_name, frame)
                    print("[OK] Image saved. Sending to AI model for analysis...")

                    try:
                        # Analyze live frame using the trained YOLOv8 model (conf=0.4 threshold)
                        results = yolo_model.predict(source=frame, conf=0.4, verbose=False)
                        
                        detected_material = ""
                        
                        # Extract the top detection with the highest confidence score
                        if len(results[0].boxes) > 0:
                            top_box = results[0].boxes[0] 
                            cls_id = int(top_box.cls[0])
                            confidence = float(top_box.conf[0])
                            
                           # Map class index to material name string
                            detected_material = yolo_model.names[cls_id].lower()
                            print(f"[AI YOLO]: Detected Material -> {detected_material.upper()} (Conf: {confidence:.2f})")
                        else:
                            print("[AI YOLO]: No material detected in frame.")

                    except Exception as ai_error:
                        print(f"[ERROR] AI model call failed: {ai_error}")
                        detected_material = ""

                   # Map detected material category to corresponding sorting command byte
                    if "plastic" in detected_material:
                        command = b'P'
                        label = "Plastic bin (P)"
                    elif "paper" in detected_material:
                        command = b'W'
                        label = "Paper bin (W)"
                    elif "metal" in detected_material:
                        command = b'M'
                        label = "Metal bin (M)"
                    else:
                        command = b'U'
                        label = "Unknown (U)"
                        print("[WARNING] Material type not clearly recognized.")

                    # Transmit sorting command character to Arduino hardware
                    arduino.write(command)
                    print(f"-> Sending to Arduino: Open {label}")

                    # Clear input buffer to ensure subsequent capture cycles remain clean
                    arduino.reset_input_buffer()

                else:
                    print("[ERROR] Could not capture frame from camera.")

            elif incoming_data == "TIMEOUT_ERROR":
                print("[WARNING] Arduino timed out waiting for a response. Ready for next detection.")

        time.sleep(0.01)

except KeyboardInterrupt:
    print("\n[STOP]: Program stopped by user...")
except Exception as e:
    print(f"[ERROR] Unexpected error: {e}")
finally:
    # Safely release system resources upon exit
    if 'cap' in locals() and cap.isOpened():
        cap.release()
    if 'arduino' in locals() and arduino.is_open:
        arduino.close()
    print("[OK] Ports cleaned and closed successfully.")

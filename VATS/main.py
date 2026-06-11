import cv2
import os
import numpy as np
from picamera2 import Picamera2
import RPi.GPIO as GPIO
import time

# --- CONFIG ---
FACES_DIR = "faces"
BUZZER_PIN = 18  # GPIO pin for buzzer (BCM numbering)

# --- GPIO SETUP ---
GPIO.setmode(GPIO.BCM)
GPIO.setup(BUZZER_PIN, GPIO.OUT)
GPIO.output(BUZZER_PIN, GPIO.LOW)

# PWM for variable-pitch tones
pwm = GPIO.PWM(BUZZER_PIN, 1000)  # Start at 1kHz (won't play until we start)
pwm.stop()

def buzzer_tone(frequency_hz, duration_ms):
    """Play a single tone at a given frequency for a given duration."""
    pwm.ChangeFrequency(frequency_hz)
    pwm.start(50)  # 50% duty cycle
    time.sleep(duration_ms / 1000.0)
    pwm.stop()

def buzzer_authorized():
    """Pleasant ascending tone: 800Hz -> 1200Hz over 300ms"""
    buzzer_tone(880, 150)   # ~A5
    time.sleep(0.05)
    buzzer_tone(1175, 150)  # ~D6

def buzzer_intruder():
    """Harsh descending alarm: 600Hz -> 200Hz, repeated for urgency"""
    for _ in range(2):
        buzzer_tone(600, 100)
        buzzer_tone(400, 100)
        buzzer_tone(200, 150)
        time.sleep(0.06)

# --- SETUP ---
if not os.path.exists(FACES_DIR):
    os.makedirs(FACES_DIR)

# Load the native OpenCV face detector
face_cascade = cv2.CascadeClassifier(cv2.data.haarcascades + 'haarcascade_frontalface_default.xml')
recognizer = cv2.face.LBPHFaceRecognizer_create()

def train_recognizer():
    faces, ids, names = [], [], {}
    label_id = 0
    
    files = [f for f in os.listdir(FACES_DIR) if f.endswith(".jpg")]
    if not files:
        # Reset recognizer if folder is empty
        return {}
        
    for file in files:
        name = os.path.splitext(file)[0]
        img = cv2.imread(os.path.join(FACES_DIR, file), cv2.IMREAD_GRAYSCALE)
        found = face_cascade.detectMultiScale(img, 1.1, 5)
        for (x, y, w, h) in found:
            faces.append(img[y:y+h, x:x+w])
            ids.append(label_id)
            names[label_id] = name
        label_id += 1
        
    if faces:
        recognizer.train(faces, np.array(ids))
    return names

# Initial training
user_names = train_recognizer()

# --- PICAMERA2 CONFIG ---
picam2 = Picamera2()
config = picam2.create_video_configuration(main={"format": 'BGR888', "size": (640, 480)})
picam2.configure(config)
picam2.start()

print("\n--- System Active ---")
print("Commands: [s] Save Face | [r] Remove Person | [q] Quit")

try:
    while True:
        frame = picam2.capture_array()
        gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
        faces = face_cascade.detectMultiScale(gray, 1.1, 4)
        
        if len(faces) == 0:
            print("Status: Scanning...          ", end="\r")
        
        for (x, y, w, h) in faces:
            roi_gray = gray[y:y+h, x:x+w]
            label_text = "Intruder!"
            box_color = (0, 0, 255) 
            
            try:
                if user_names:
                    id_label, confidence = recognizer.predict(roi_gray)
                    if confidence < 65:
                        name = user_names.get(id_label, "Unknown")
                        label_text = f"{name} ({100-confidence:.0f}%)"
                        box_color = (0, 255, 0)
                        # Authorized: pleasant ascending tone
                        buzzer_authorized()
                    else:
                        print(f"Flag: INTRUDER!               ", end="\r")
                        # Intruder: harsh descending alarm
                        buzzer_intruder()
                else:
                    label_text = "No Database"
                    box_color = (0, 165, 255)
            except:
                label_text = "Error"
            
            cv2.rectangle(frame, (x, y), (x+w, y+h), box_color, 2)
            cv2.rectangle(frame, (x, y-30), (x+w, y), box_color, -1)
            cv2.putText(frame, label_text, (x + 5, y - 10), 
                        cv2.FONT_HERSHEY_SIMPLEX, 0.6, (255, 255, 255), 2)

        cv2.imshow('Pi Camera Security', frame)
        key = cv2.waitKey(10) & 0xFF
        
        if key == ord('q'):
            break
            
        elif key == ord('s'):
            if len(faces) > 0:
                print("\n[SAVE MODE] Switch to terminal.")
                name_input = input("Enter name for this person: ").strip()
                if name_input:
                    (x, y, w, h) = faces[0]
                    cv2.imwrite(f"{FACES_DIR}/{name_input}.jpg", gray[y:y+h, x:x+w])
                    user_names = train_recognizer()
                    print(f"Success: {name_input} added.")
            else:
                print("\nNo face detected.")

        elif key == ord('r'):
            print("\n--- Current People in Database ---")
            known_people = [os.path.splitext(f)[0] for f in os.listdir(FACES_DIR) if f.endswith(".jpg")]
            
            if not known_people:
                print("Database is already empty.")
            else:
                for i, p in enumerate(known_people):
                    print(f"[{i}] {p}")
                
                try:
                    choice = input("Enter the number or name to remove (or 'c' to cancel): ").strip()
                    if choice.lower() == 'c':
                        print("Cancelled.")
                    else:
                        # Check if they typed a number or a name
                        target = ""
                        if choice.isdigit() and int(choice) < len(known_people):
                            target = known_people[int(choice)]
                        else:
                            target = choice
                        
                        file_path = f"{FACES_DIR}/{target}.jpg"
                        if os.path.exists(file_path):
                            os.remove(file_path)
                            user_names = train_recognizer() # Retrain
                            print(f"Removed: {target}")
                        else:
                            print(f"Error: Could not find {target}")
                except Exception as e:
                    print(f"Error: {e}")

finally:
    picam2.stop()
    cv2.destroyAllWindows()
    pwm.stop()
    GPIO.output(BUZZER_PIN, GPIO.LOW)
    GPIO.cleanup()
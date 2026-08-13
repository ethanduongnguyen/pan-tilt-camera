import cv2 as cv
import mediapipe as mp
import serial
import time
import socket
from pathlib import Path
from mediapipe.tasks import python
from mediapipe.tasks.python import vision
from threaded_background_reader import LatestFrameReader

BASE_DIR = Path(__file__).resolve().parent.parent

TASKS_PATH = BASE_DIR / 'python' / 'pose_landmarker_full.task'

# Use this for wired connection to ESP32
PORT = 'COM4'
BAUD_RATE = 115200

# Configure wireless connection via WiFi
ESP32_IP = "192.168.1.246"
UDB_PORT = 4210
use_udp = True

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
print(f"Ready to send wireless UDP packets to {ESP32_IP}:{UDB_PORT}")

esp32 = None
# try:
#     esp32 = serial.Serial(PORT, BAUD_RATE, timeout = 1)
#     time.sleep(2)
#     print(f"Connected to ESP32 on {PORT}")
# except Exception as e:
#     print(f"Warning! Could not connect to {PORT}. Running in simulation mode without hardware.")

# Use this for webcam or computer-based simulation
VIDEO_SOURCE = 0
CAMERA_URL = "http://192.168.1.245:81/stream"

# Simulated initial servo angles
pan_angle = 90
tilt_angle = 90

# Proportional Control Constants
Kp_pan = 0.02
Kp_tilt = 0.02

# Initialize Mediapipe Tasks API
base_options = python.BaseOptions(model_asset_path = str(TASKS_PATH))
options = vision.PoseLandmarkerOptions(
    base_options = base_options,
    running_mode = vision.RunningMode.IMAGE,
    num_poses = 1,
    min_pose_detection_confidence = 0.7,
    min_tracking_confidence = 0.7
)
detector = vision.PoseLandmarker.create_from_options(options)

# Start video capture
cap = LatestFrameReader(CAMERA_URL)

if not cap.isOpened():
    print("Failed to open camera stream. Please try again.")

# Deadzone
DEADZONE_X = 20
DEADZONE_Y = 20

missed_frames = 0
MAX_MISSED_FRAMES = 150

while cap.isOpened():
    frame = cap.read()
    if frame is None:
        missed_frames += 1
        if missed_frames > MAX_MISSED_FRAMES:
            print("No frames received. Exiting.")
            break
        cv.waitKey(20)
        continue
    missed_frames = 0
    
    h, w, _ = frame.shape
    frame_center_x, frame_center_y = int(w / 2), int(h / 2)
    
    # Convert BGR to RGB
    image_rgb = cv.cvtColor(frame, cv.COLOR_BGR2RGB)
    mp_image = mp.Image(image_format=mp.ImageFormat.SRGB, data=image_rgb)
    
    detection_result = detector.detect(mp_image)
    
    cv.drawMarker(frame, (frame_center_x, frame_center_y), (0, 255, 0), cv.MARKER_CROSS, 20, 2)
    
    # Displays deadzone around center crosshair
    # cv.rectangle(frame,
    #             (frame_center_x - DEADZONE_X, frame_center_y - DEADZONE_Y),
    #             (frame_center_x + DEADZONE_X, frame_center_y + DEADZONE_Y),
    #             (0, 255, 255), 1)
    
    if detection_result.pose_landmarks:
        landmarks = detection_result.pose_landmarks[0]
        
        left_shoulder = landmarks[11]
        right_shoulder = landmarks[12]
        
        body_center_x = int(((left_shoulder.x + right_shoulder.x) / 2) * w)
        body_center_y = int(((left_shoulder.y + right_shoulder.y) / 2) * h)

        cv.circle(frame, (body_center_x, body_center_y), 4, (0, 0, 255), -1)
        
        # Calculate raw error
        error_x = body_center_x - frame_center_x
        error_y = body_center_y - frame_center_y
        
        # Apply deadzone
        if abs(error_x) < DEADZONE_X:
            error_x = 0
        if abs(error_y) < DEADZONE_Y:
            error_y = 0
        
        # Calculate simulated step size    
        pan_step = error_x * Kp_pan
        tilt_step = error_y * Kp_tilt
        
        pan_angle -= pan_step 
        tilt_angle += tilt_step
        
        pan_angle = max(0, min(180, pan_angle))
        tilt_angle = max(0, min(180, tilt_angle))
        
        status_color = (0, 255, 0) if error_x == 0 and error_y == 0 else (0, 0, 255)
        
        # cv.putText(frame, f"Error X: {error_x} | Simulated Pan Angle: {int(pan_angle)}", (10, 30), 
        #             cv.FONT_HERSHEY_SIMPLEX, 0.7, status_color, 2)
        # cv.putText(frame, f"Error Y: {error_y} | Simulated Tilt Angle: {int(tilt_angle)}", (10, 60), 
        #             cv.FONT_HERSHEY_SIMPLEX, 0.7, status_color, 2)
        
        # Send data to ESP32
        if use_udp:
            # Format: pan, tilt \n
            command = f"{int(error_x)},{int(error_y)}\n"
            sock.sendto(command.encode('utf-8'), (ESP32_IP, UDB_PORT))
        
    cv.imshow('ESP32-CAM View', frame)
    
    if cv.waitKey(1) == ord('q'):
        break
    
if esp32 is not None:
    esp32.close()    

cap.release()
cv.destroyAllWindows()
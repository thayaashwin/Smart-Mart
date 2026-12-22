import cv2
from ultralytics import YOLO

MODEL_PATH = r"My First Project.v9i.yolov9\runs\detect\train\weights\best.pt"
STREAM_URL = "http://10.218.185.99:81/stream"

CONFIDENCE = 0.50
IOU = 0.45

print("Loading YOLO model...")
model = YOLO(MODEL_PATH)
print("Model loaded!")

print("Connecting to ESP32-CAM...")
cap = cv2.VideoCapture(STREAM_URL)

if not cap.isOpened():
    print("ERROR: Could not connect to ESP32-CAM")
    exit()

print("ESP32-CAM connected!")
print("Starting product detection...")
#print("Notebook detection DISABLED")
print("Press Q to quit.")

while True:

    ret, frame = cap.read()

    if not ret:
        continue

    frame = cv2.resize(frame, (640, 480))

    results = model(
        frame,
        imgsz=640,
        conf=CONFIDENCE,
        iou=IOU,
        classes=[0, 1, 2],
        max_det=10,
        verbose=False
    )

    annotated_frame = results[0].plot()

    cv2.imshow(
        "RetailEdge AI - Product Detection",
        annotated_frame
    )

    if cv2.waitKey(1) & 0xFF == ord("q"):
        break

cap.release()
cv2.destroyAllWindows()
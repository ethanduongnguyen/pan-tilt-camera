import threading
import cv2 as cv
import time

class LatestFrameReader():
    def __init__(self, src, first_frame_timeout = 5.0):
        self.cap = cv.VideoCapture(src)
        self.lock = threading.Lock()
        self.frame = None
        self.running = True
        self.thread = threading.Thread(target=self._reader, daemon=True)
        self.thread.start()
        
        start = time.time()
        while self.frame is None and time.time() - start < first_frame_timeout:
            time.sleep(0.02)
        if self.frame is None:
            print(f"Warning: no frame received within {first_frame_timeout}s of connecting.")
        
    def _reader(self):
        while self.running:
            ret, frame = self.cap.read()
            if not ret:
                continue
            with self.lock:
                self.frame = frame
                
    def read(self):
        with self.lock:
            return None if self.frame is None else self.frame.copy()
        
    def isOpened(self):
        return self.cap.isOpened()
    
    def release(self):
        self.running = False
        self.thread.join()
        self.cap.release()
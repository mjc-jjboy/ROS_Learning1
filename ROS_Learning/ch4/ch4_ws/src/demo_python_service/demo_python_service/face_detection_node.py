import rclpy
from rclpy.node import Node
from ch4_interfaces.srv import FaceDetector
import face_recognition
import cv2
from ament_index_python.packages import get_package_share_directory
from rcl_interfaces.msg import SetParametersResult
from cv_bridge import CvBridge
import os
import time

class FaceDetectionNode(Node):
    def __init__(self):
        super().__init__('face_detection_node')
        self.bridge = CvBridge()
        self.default_image_path = os.path.join(get_package_share_directory('demo_python_service'), 'resource', 'default.jpg')
        self.get_logger().info("Face Detection Node has been started.")
        self.declare_parameters(
            namespace='',
            parameters=[
                ('number_of_times_to_upsample', 1),
                ('model', 'hog'),
            ],
        )
        self.srv = self.create_service(FaceDetector, 'detect_faces', self.detect_faces_callback)
        self.number_of_times_to_upsample = self.get_parameter("number_of_times_to_upsample").value
        self.model = self.get_parameter("model").value
        self.add_on_set_parameters_callback(self.parameter_callback)

    def parameter_callback(self, params):
        for param in params:
            self.get_logger().info(f"Parameter '{param.name}' changed to {param.value}")
            if param.name == "number_of_times_to_upsample":
                self.number_of_times_to_upsample = param.value
            elif param.name == "model":
                self.model = param.value
        return SetParametersResult(successful=True)

    def detect_faces_callback(self, request, response):
        if request.image.data:
            cv_image = self.bridge.imgmsg_to_cv2(request.image, desired_encoding='bgr8')
        else:
            cv_image = cv2.imread(self.default_image_path)
            self.get_logger().warn("No image data received, using default image.")
        
        start_time = time.time()
        self.get_logger().info("Starting face detection...")
        face_locations = face_recognition.face_locations(cv_image,number_of_times_to_upsample=self.number_of_times_to_upsample,model=self.model)
        response.use_time = time.time() - start_time
        response.face_count = len(face_locations)
        for (top, right, bottom, left) in face_locations:
            response.top.append(top)
            response.right.append(right)
            response.bottom.append(bottom)
            response.left.append(left)

        display_image = cv_image.copy()
        for (top, right, bottom, left) in face_locations:
            cv2.rectangle(display_image, (left, top), (right, bottom), (0, 255, 0), 2)
        cv2.imshow('Face Detection Result', display_image)
        cv2.waitKey(1)

        self.get_logger().info(f"Detected {response.face_count} faces in {response.use_time:.2f} seconds.")
        return response

def main():
    rclpy.init()
    node = FaceDetectionNode()
    try:
        rclpy.spin(node)
    finally:
        cv2.destroyAllWindows()
        rclpy.shutdown()